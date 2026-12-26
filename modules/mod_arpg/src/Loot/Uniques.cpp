#include "Loot/Uniques.h"
#include "Core/LootSubstitution.h"
#include "Loot/Substitution.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"
#include "Random.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <unordered_map>

namespace
{
    struct PowerDef
    {
        uint32 id = 0;
        std::string name;
        Arpg::Core::PowerTrigger trigger = Arpg::Core::PowerTrigger::ChanceOnHit;
        Arpg::Core::PowerKind kind = Arpg::Core::PowerKind::Damage;
        uint32 schoolMask = 1;
        float radius = 0.0f;
        uint32 maxTargets = 1;
        uint32 spellId = 0;
        uint32 durationMs = 0, value1 = 0, value2 = 0;   // arpg_unique_power_extra (m52)
        std::map<int, Arpg::Core::PowerTierRange> tiers;
    };

    struct UniqueDef
    {
        uint32 id = 0;
        std::string name;
        uint32 powerId = 0;
        uint32 inventoryType = 0;
        uint32 armorSubclass = 0;
        uint32 weaponMask = 0;          // m52, arpg_unique_rule: weapon subclasses it can sit on (0 = any / not a weapon)
        uint32 classMask = 0x7FF;       // m52: classes that get it (bit = class id - 1)
    };

    std::mutex g_lock;
    std::map<uint32, PowerDef> g_powers;
    std::map<uint32, UniqueDef> g_uniques;
    std::unordered_map<uint32, Arpg::Loot::UniqueRoll> g_items;   // item guid -> roll

    char const* Roman(int t)
    {
        static char const* const r[] = { "", "I", "II", "III", "IV", "V", "VI", "VII", "VIII" };
        return t >= 0 && t <= 8 ? r[t] : "?";
    }

    uint32 PlainInv(uint32 inv) { return inv == INVTYPE_ROBE ? uint32(INVTYPE_CHEST) : inv; }

    // Slots whose armour comes in cloth / leather / mail / plate.
    bool TypedSlot(uint32 inv)
    {
        switch (inv)
        {
            case INVTYPE_HEAD: case INVTYPE_SHOULDERS: case INVTYPE_CHEST: case INVTYPE_ROBE: case INVTYPE_WAIST:
            case INVTYPE_LEGS: case INVTYPE_FEET: case INVTYPE_WRISTS: case INVTYPE_HANDS: return true;
            default: return false;
        }
    }

    bool ForClass(UniqueDef const& u, Player* p)
    {
        return !p || Arpg::Core::UniqueFitsClass(int(p->GetClass()), u.classMask, u.weaponMask);
    }

    // Does this Unique go on this base for this player (g_lock not needed: works on a copy or under the caller's lock)?
    // itemLevelReq = the base's required level: a Warrior's plate starts at 40, so his level-30 base is mail.
    bool FitsBase(UniqueDef const& u, Player* p, uint32 inv, uint32 itemClass, uint32 sub, uint32 itemLevelReq)
    {
        if (PlainInv(u.inventoryType) != PlainInv(inv) || !ForClass(u, p))
            return false;
        if (u.armorSubclass && !(itemClass == ITEM_CLASS_ARMOR && sub == u.armorSubclass))
            return false;
        if (itemClass == ITEM_CLASS_WEAPON)
            return (!u.weaponMask || (u.weaponMask & (1u << sub))) &&
                (!p || (Arpg::Core::ClassWeaponMask(int(p->GetClass())) & (1u << sub)));
        return !p || !TypedSlot(inv) || sub == Arpg::Core::ClassArmorSubclass(int(p->GetClass()), int(itemLevelReq));
    }

    Arpg::Loot::ActivePower Fill(PowerDef const& d, uint32 itemGuid, Arpg::Core::RolledPower const& roll, uint32 cooldownMs)
    {
        Arpg::Loot::ActivePower out;
        out.itemGuid = itemGuid;
        out.powerId = d.id;
        out.name = d.name;
        out.trigger = d.trigger;
        out.kind = d.kind;
        out.triggerValue = roll.trigger;
        out.magnitude = roll.magnitude;
        out.cooldownMs = cooldownMs;
        out.radius = d.radius;
        out.maxTargets = d.maxTargets;
        out.schoolMask = d.schoolMask;
        out.spellId = d.spellId;
        out.durationMs = d.durationMs;
        out.value1 = d.value1;
        out.value2 = d.value2;
        return out;
    }

    uint32 BaseFor(UniqueDef const& u, Player* p, uint32 quality, int level, bool classWeapons)
    {
        uint32 armor = u.armorSubclass;
        if (!armor && p && TypedSlot(u.inventoryType))
            armor = Arpg::Core::ClassArmorSubclass(int(p->GetClass()), level);
        uint32 weapons = u.weaponMask;
        if (weapons && classWeapons && p)
            weapons &= Arpg::Core::ClassWeaponMask(int(p->GetClass()));
        return Arpg::Loot::FindBaseItem(u.inventoryType, armor, quality, level, weapons);
    }
}

namespace Arpg::Loot
{
    std::string LoadUniques()
    {
        std::map<uint32, PowerDef> powers;
        std::map<uint32, UniqueDef> uniques;
        std::unordered_map<uint32, UniqueRoll> items;
        if (QueryResult r = WorldDatabase.Query("SELECT id, name, `trigger`, kind, school_mask, radius, max_targets, spell_id FROM arpg_unique_power"))
            do
            {
                Field* f = r->Fetch();
                PowerDef p;
                p.id = f[0].GetUInt32();
                p.name = f[1].GetString();
                p.trigger = Core::PowerTrigger(f[2].GetUInt8());
                p.kind = Core::PowerKind(f[3].GetUInt8());
                p.schoolMask = f[4].GetUInt32();
                p.radius = f[5].GetFloat();
                p.maxTargets = std::max<uint32>(1, f[6].GetUInt8());
                p.spellId = f[7].GetUInt32();
                powers[p.id] = p;
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT power_id, tier, trigger_min, trigger_max, magnitude_min, magnitude_max, cooldown_ms FROM arpg_unique_power_tier"))
            do
            {
                Field* f = r->Fetch();
                auto it = powers.find(f[0].GetUInt32());
                if (it != powers.end())
                    it->second.tiers[int(f[1].GetUInt8())] = Core::PowerTierRange{ int(f[2].GetInt16()), int(f[3].GetInt16()),
                        int(f[4].GetInt16()), int(f[5].GetInt16()), f[6].GetUInt32() };
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT power_id, duration_ms, value1, value2 FROM arpg_unique_power_extra"))
            do
            {
                Field* f = r->Fetch();
                auto it = powers.find(f[0].GetUInt32());
                if (it != powers.end())
                {
                    it->second.durationMs = f[1].GetUInt32();
                    it->second.value1 = f[2].GetUInt32();
                    it->second.value2 = f[3].GetUInt32();
                }
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT id, name, power_id, inventory_type, armor_subclass FROM arpg_unique"))
            do
            {
                Field* f = r->Fetch();
                UniqueDef u;
                u.id = f[0].GetUInt32();
                u.name = f[1].GetString();
                u.powerId = f[2].GetUInt32();
                u.inventoryType = f[3].GetUInt8();
                u.armorSubclass = f[4].GetUInt8();
                uniques[u.id] = u;
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT unique_id, weapon_mask, class_mask FROM arpg_unique_rule"))
            do
            {
                Field* f = r->Fetch();
                auto it = uniques.find(f[0].GetUInt32());
                if (it != uniques.end())
                {
                    it->second.weaponMask = f[1].GetUInt32();
                    it->second.classMask = f[2].GetUInt32();
                }
            } while (r->NextRow());
        CharacterDatabase.DirectExecute("DELETE u FROM item_instance_arpg_unique u LEFT JOIN item_instance i ON i.guid = u.item_guid WHERE i.guid IS NULL");
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, unique_id, tier, trigger_value, magnitude, perfect FROM item_instance_arpg_unique"))
            do
            {
                Field* f = r->Fetch();
                UniqueRoll u;
                u.uniqueId = f[1].GetUInt32();
                auto d = uniques.find(u.uniqueId);
                u.powerId = d == uniques.end() ? 0 : d->second.powerId;
                u.tier = int(f[2].GetUInt8());
                u.power.trigger = int(f[3].GetInt16());
                u.power.magnitude = int(f[4].GetInt16());
                u.power.perfect = f[5].GetUInt8() != 0;
                items[f[0].GetUInt32()] = u;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_powers = std::move(powers);
        g_uniques = std::move(uniques);
        g_items = std::move(items);
        std::string msg = "uniques=" + std::to_string(g_uniques.size()) + " powers=" + std::to_string(g_powers.size()) +
            " unique_items=" + std::to_string(g_items.size());
        // The core drops a suffix id the server's ItemRandomSuffix.dbc does not know, and the planned Unique with it: the
        // looted item would be a plain blue. New Uniques need `build-client-patch.py --server` + a restart.
        Arpg::Settings const& cfg = sArpgConfig.Get();
        uint32 noNameRow = 0;
        if (cfg.displayEnabled && cfg.displaySuffixBase)
            for (auto const& kv : g_uniques)
                if (!sItemRandomSuffixStore.LookupEntry(cfg.displaySuffixBase + 1000 + kv.first))
                    ++noNameRow;
        msg += " no_name_row=" + std::to_string(noNameRow);
        if (noNameRow)
            TC_LOG_ERROR("server.loading", "mod_arpg: %u Unique(s) have no row in the server's ItemRandomSuffix.dbc and will not "
                "drop: run arpg/client-patch/build-client-patch.py --server and restart", noNameRow);
        TC_LOG_INFO("server.loading", "mod_arpg: %s", msg.c_str());
        return msg;
    }

    uint32 UniqueForBase(Player* player, uint32 inventoryType, uint32 itemClass, uint32 itemSubClass, uint32 itemLevelReq)
    {
        std::vector<uint32> fits;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& kv : g_uniques)
                if (FitsBase(kv.second, player, inventoryType, itemClass, itemSubClass, itemLevelReq))
                    fits.push_back(kv.first);
        }
        return fits.empty() ? 0 : fits[urand(0, uint32(fits.size()) - 1)];
    }

    bool UniqueFitsBase(Player* player, uint32 uniqueId, uint32 inventoryType, uint32 itemClass, uint32 itemSubClass, uint32 itemLevelReq)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_uniques.find(uniqueId);
        return it != g_uniques.end() && FitsBase(it->second, player, inventoryType, itemClass, itemSubClass, itemLevelReq);
    }

    bool PickUniqueDrop(Player* player, uint32 wanted, int level, uint32& uniqueId, uint32& baseItem)
    {
        std::vector<UniqueDef> pool;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& kv : g_uniques)
                if (ForClass(kv.second, player))
                    pool.push_back(kv.second);
        }
        for (size_t i = pool.size(); i > 1; --i)
            std::swap(pool[i - 1], pool[urand(0, uint32(i - 1))]);
        std::stable_partition(pool.begin(), pool.end(), [wanted](UniqueDef const& u) { return u.id == wanted; });
        // Bases at the player's level first; only when no Unique has one, a blue a little higher up (very low levels).
        for (int up = 0; up <= 10; ++up)
            for (UniqueDef const& u : pool)
            {
                baseItem = BaseFor(u, player, ITEM_QUALITY_RARE, level + up, true);
                if (!baseItem && !up)
                    baseItem = BaseFor(u, player, ITEM_QUALITY_UNCOMMON, level, true);
                if (baseItem)
                {
                    uniqueId = u.id;
                    return true;
                }
            }
        return false;
    }

    uint32 UniqueBase(Player* player, uint32 uniqueId, uint32 quality, int level)
    {
        UniqueDef u;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_uniques.find(uniqueId);
            if (it == g_uniques.end())
                return 0;
            u = it->second;
        }
        return BaseFor(u, player, quality, level, false);
    }

    bool TestPower(uint32 uniqueId, int tier, ActivePower& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto u = g_uniques.find(uniqueId);
        auto p = u == g_uniques.end() ? g_powers.end() : g_powers.find(u->second.powerId);
        if (p == g_powers.end() || !p->second.tiers.count(tier))
            return false;
        Core::PowerTierRange const& r = p->second.tiers.at(tier);
        Core::RolledPower const best = Core::RollPower(r, p->second.trigger, []() { return 0.999999; });
        out = Fill(p->second, 0xFFF00000u + uniqueId, best, r.cooldownMs);
        return true;
    }

    bool UniqueSlot(uint32 uniqueId, uint32& inventoryType, uint32& armorSubclass)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_uniques.find(uniqueId);
        if (it == g_uniques.end())
            return false;
        inventoryType = it->second.inventoryType;
        armorSubclass = it->second.armorSubclass;
        return true;
    }

    bool MakeUnique(Player* player, Item* item, uint32 uniqueId, int tier, std::string& message)
    {
        UniqueDef def;
        PowerDef power;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto u = g_uniques.find(uniqueId);
            if (u == g_uniques.end())
            {
                message = "unknown unique " + std::to_string(uniqueId);
                return false;
            }
            def = u->second;
            auto p = g_powers.find(def.powerId);
            if (p == g_powers.end() || !p->second.tiers.count(tier))
            {
                message = "power " + std::to_string(def.powerId) + " has no tier " + std::to_string(tier);
                return false;
            }
            power = p->second;
        }
        Core::PowerTierRange range = power.tiers[tier];
        UniqueRoll roll;
        roll.uniqueId = uniqueId;
        roll.powerId = power.id;
        roll.tier = tier;
        roll.power = Core::RollPower(range, power.trigger, []() { return rand_norm(); });

        uint32 guid = item->GetGUID().GetCounter();
        CharacterDatabase.DirectPExecute("REPLACE INTO item_instance_arpg_unique (item_guid, unique_id, tier, trigger_value, magnitude, perfect) "
            "VALUES (%u, %u, %u, %d, %d, %u)", guid, uniqueId, uint32(tier), roll.power.trigger, roll.power.magnitude, roll.power.perfect ? 1u : 0u);
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_items[guid] = roll;
        }

        Arpg::Settings s = sArpgConfig.Get();
        if (s.displayEnabled)
        {
            if (uint32 lineId = UniqueDisplayId(roll))
                item->SetEnchantment(PROP_ENCHANTMENT_SLOT_4, lineId, 0, 0);
            // Name: "<base> - <Unique name>" until the Item-sparse patch gives Uniques their own names (m6).
            item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, -int32(s.displaySuffixBase + 1000 + uniqueId));
        }
        item->SetState(ITEM_CHANGED, player);
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "unique made " + DescribeUnique(roll));
        message = DescribeUnique(roll);
        return true;
    }

    bool PowerFor(uint32 itemGuid, ActivePower& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_items.find(itemGuid);
        if (it == g_items.end())
            return false;
        auto p = g_powers.find(it->second.powerId);
        if (p == g_powers.end())
            return false;
        auto t = p->second.tiers.find(it->second.tier);
        out = Fill(p->second, itemGuid, it->second.power, t == p->second.tiers.end() ? 0 : t->second.cooldownMs);
        return true;
    }

    uint32 UniqueDisplayId(UniqueRoll const& roll)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        if (!s.displayEnabled || !roll.uniqueId)
            return 0;
        Core::PowerTierRange range;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto p = g_powers.find(roll.powerId);
            if (p == g_powers.end() || !p->second.tiers.count(roll.tier))
                return 0;
            range = p->second.tiers.at(roll.tier);
        }
        // Power line: id = UniqueBase + power*1000 + tier*100 + combo (trigger step x magnitude step), the order the
        // client generator writes (arpg/client-patch/build-client-patch.py).
        int lo = std::min(range.triggerMin, range.triggerMax);
        int nMag = (range.magnitudeMax - range.magnitudeMin) / 5 + 1;
        int combo = (roll.power.trigger - lo) * nMag + (roll.power.magnitude - range.magnitudeMin) / 5;
        if (combo < 0 || combo >= 100)
            return 0;
        return s.displayUniqueBase + roll.powerId * 1000 + uint32(roll.tier) * 100 + uint32(combo);
    }

    UniqueRoll UniqueOf(uint32 itemGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_items.find(itemGuid);
        return it == g_items.end() ? UniqueRoll() : it->second;
    }

    std::string DescribeUnique(UniqueRoll const& u)
    {
        if (!u.uniqueId)
            return "unique=none";
        std::string name;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_uniques.find(u.uniqueId);
            name = it == g_uniques.end() ? "?" : it->second.name;
        }
        return "unique=" + std::to_string(u.uniqueId) + " \"" + name + "\" tier=" + Roman(u.tier) + " trigger=" +
            std::to_string(u.power.trigger) + " magnitude=" + std::to_string(u.power.magnitude) + (u.power.perfect ? " perfect" : "");
    }
}
