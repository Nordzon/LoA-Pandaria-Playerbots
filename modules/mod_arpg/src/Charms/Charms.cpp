#include "Charms/Charms.h"

#include "ArpgConfig.h"
#include "Core/Charms.h"
#include "Core/AffixEffects.h"
#include "Core/DisplayEnchant.h"
#include "Loot/AffixRoller.h"
#include "Loot/AffixStats.h"
#include "Loot/AffixEffects.h"
#include "Loot/BossPity.h"
#include "Loot/Budget.h"
#include "Loot/GiveItem.h"
#include "Loot/ItemLocks.h"
#include "Loot/PersonalLoot.h"
#include "Loot/ZoneLevels.h"
#include "Monsters/Champions.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Bag.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Timer.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>

namespace
{
    struct CharmAffix
    {
        uint32 id = 0;
        std::string name;
        int kind = 0;           // 0 flat stat, 1 effect
        std::string what;
        int weight = 0;
        int minLevel = 1;
        int32 lo = 0, hi = 0;
    };
    struct UniqueLine
    {
        int kind = 0;
        std::string what;
        int32 lo = 0, hi = 0;
    };
    struct Line
    {
        int kind = 0;
        std::string what;
        int32 value = 0;
    };
    struct Applied
    {
        std::vector<Line> lines;
    };
    struct PlayerState
    {
        uint32 nextScan = 0;
        std::map<uint32, Applied> applied;   // charm item low guid -> lines applied
        std::set<uint32> pendingPlace;       // m23: charms just picked up, moved into a free charm slot at the next scan
    };

    std::mutex g_lock;
    std::vector<CharmAffix> g_affixes;
    std::map<uint32, std::vector<UniqueLine>> g_unique;          // item entry -> fixed lines
    std::unordered_map<uint32, std::vector<Line>> g_lines;       // charm item low guid -> its lines
    std::unordered_map<uint32, PlayerState> g_players;           // player low guid
    ItemTemplate const* g_ringProto = nullptr;                    // B reference: an epic ring

    void Rec(Player* p, std::string const& line)
    {
        if (p && Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), line);
    }

    int CharmSize(uint32 entry)
    {
        switch (entry)
        {
            case Arpg::Charms::SmallCharm: return 1;
            case Arpg::Charms::LargeCharm: return 2;
            case Arpg::Charms::GrandCharm: return 3;
            default: return 0;
        }
    }

    bool IsUniqueCharm(uint32 entry)
    {
        return entry == Arpg::Charms::HeartOfThePandaren || entry == Arpg::Charms::GoblinsLuckyCoin ||
            entry == Arpg::Charms::RiftwalkersSigil;
    }

    // Short names for Describe ("sta", "mf"...).
    std::string ShortName(Line const& l)
    {
        static std::map<std::string, std::string> const m =
        {
            { "strength", "str" }, { "agility", "agi" }, { "intellect", "int" }, { "stamina", "sta" },
            { "crit_rating", "crit" }, { "haste_rating", "haste" }, { "mastery_rating", "mastery" },
            { "magic_find_pct", "mf" }, { "gold_find_pct", "gf" }, { "xp_pct", "xp" }, { "move_speed_pct", "speed" },
            { "armor_pct", "armor" }, { "dmg_vs_elite_pct", "elite_dmg" }, { "dr_vs_elite_pct", "elite_dr" },
        };
        auto it = m.find(l.what);
        return it == m.end() ? l.what : it->second;
    }

    void ApplyLines(Player* p, std::vector<Line> const& lines, bool apply)
    {
        std::vector<Arpg::Loot::EffectLine> effects;
        for (Line const& l : lines)
        {
            if (l.kind == 0)
            {
                if (uint32 mod = Arpg::Loot::StatModFromName(l.what))
                    Arpg::Loot::ApplyStatLine(p, mod, l.value, apply);
            }
            else if (Arpg::Core::Effect e = Arpg::Core::EffectFromName(l.what); e != Arpg::Core::Effect::None)
                effects.push_back({ int(e), l.value });
        }
        if (!effects.empty())
            Arpg::Loot::ApplyEffectLines(p, effects, apply);
    }

    // Charms inside the character's equipped pouch(es).
    std::set<uint32> CharmsInPouch(Player* p, bool& pouchEquipped)
    {
        std::set<uint32> out;
        pouchEquipped = false;
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
        {
            Bag* bag = p->GetBagByPos(slot);
            if (!bag || !Arpg::Charms::IsPouch(bag->GetEntry()))
                continue;
            pouchEquipped = true;
            // m23: only the pouch's charm slots (its first charm_slots positions) count; charms elsewhere are inert.
            Arpg::Charms::BagTier const* tier = Arpg::Charms::GetBagTier(bag->GetEntry());
            uint32 const charmSlots = std::min<uint32>(tier ? tier->charmSlots : 8u, bag->GetBagSize());
            for (uint32 i = 0; i < charmSlots; ++i)
                if (Item* it = bag->GetItemByPos(uint8(i)))
                    if (Arpg::Charms::IsCharm(it->GetEntry()))
                        out.insert(it->GetGUID().GetCounter());
        }
        return out;
    }

    // m23: a freshly picked-up charm goes into a free charm slot of the equipped pouch (charms may also stay in any other
    // slot; only freshly picked ones are moved, never one the player put somewhere on purpose).
    void PlacePending(Player* p)
    {
        std::set<uint32> pending;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_players.find(p->GetGUID().GetCounter());
            if (it == g_players.end() || it->second.pendingPlace.empty())
                return;
            pending.swap(it->second.pendingPlace);
        }
        Bag* pouch = nullptr;
        uint8 pouchSlot = 0;
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END && !pouch; ++slot)
            if (Bag* b = p->GetBagByPos(slot))
                if (Arpg::Charms::IsPouch(b->GetEntry()))
                {
                    pouch = b;
                    pouchSlot = slot;
                }
        if (!pouch)
            return;
        Arpg::Charms::BagTier const* tier = Arpg::Charms::GetBagTier(pouch->GetEntry());
        uint32 const charmSlots = std::min<uint32>(tier ? tier->charmSlots : 8u, pouch->GetBagSize());
        for (uint32 low : pending)
        {
            Item* item = p->GetItemByGuid(ObjectGuid(HighGuid::Item, low));
            if (!item || (item->GetBagSlot() == pouchSlot && item->GetSlot() < charmSlots))
                continue;
            uint32 pos = 0;
            while (pos < charmSlots && pouch->GetItemByPos(uint8(pos)))
                ++pos;
            if (pos >= charmSlots)
                break;   // charm slots full: the charm stays where it landed
            ItemPosCountVec dest;
            if (p->CanStoreItem(pouchSlot, uint8(pos), dest, item, false) == EQUIP_ERR_OK && !dest.empty())
            {
                p->SwapItem(item->GetPos(), dest.front().pos);
                Rec(p, "charm placed guid=" + std::to_string(low) + " pos=" + std::to_string(pos));
            }
        }
    }

    void Scan(Player* p)
    {
        PlacePending(p);
        bool equipped = false;
        std::set<uint32> want = CharmsInPouch(p, equipped);
        uint32 const pg = p->GetGUID().GetCounter();
        std::vector<std::pair<uint32, std::vector<Line>>> toRemove, toAdd;
        {
            std::lock_guard<std::mutex> l(g_lock);
            PlayerState& st = g_players[pg];
            for (auto it = st.applied.begin(); it != st.applied.end();)
            {
                if (!want.count(it->first))
                {
                    toRemove.push_back({ it->first, it->second.lines });
                    it = st.applied.erase(it);
                }
                else
                    ++it;
            }
            for (uint32 g : want)
            {
                if (st.applied.count(g))
                    continue;
                auto li = g_lines.find(g);
                if (li == g_lines.end())
                    continue;   // not rolled (yet)
                st.applied[g].lines = li->second;
                toAdd.push_back({ g, li->second });
            }
        }
        for (auto const& r : toRemove)
        {
            ApplyLines(p, r.second, false);
            Rec(p, "charm remove guid=" + std::to_string(r.first) + " lines=" + std::to_string(r.second.size()));
        }
        for (auto const& a : toAdd)
        {
            ApplyLines(p, a.second, true);
            Rec(p, "charm apply guid=" + std::to_string(a.first) + " lines=" + std::to_string(a.second.size()));
        }
    }

    void SaveLines(uint32 itemLow, std::vector<Line> const& lines, std::vector<uint32> const& displays)
    {
        CharacterDatabase.DirectPExecute("DELETE FROM item_instance_arpg_charm WHERE item_guid = %u", itemLow);
        for (size_t i = 0; i < lines.size(); ++i)
            CharacterDatabase.DirectPExecute("INSERT INTO item_instance_arpg_charm (item_guid, position, kind, what, value, display_id) "
                "VALUES (%u, %u, %u, '%s', %d, %u)", itemLow, uint32(i), uint32(lines[i].kind), lines[i].what.c_str(), lines[i].value,
                i < displays.size() ? displays[i] : 0u);
    }

    // Kind of a kill for the drop table (same rules as potions).
    int KindOf(Creature* killed)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        uint32 entry = killed->GetEntry();
        if (Arpg::Loot::IsBossEntry(Arpg::Monsters::BaseEntry(entry)))
            return int(Arpg::Core::KillKind::Boss);
        if (s.superuniqueEntryOffset && entry >= s.superuniqueEntryOffset && entry < s.superuniqueEntryOffset + 300000)
            return int(Arpg::Core::KillKind::Superunique);
        if (Arpg::Monsters::WasChampionKill(killed))
            return int(Arpg::Core::KillKind::Champion);
        CreatureTemplate const* t = killed->GetCreatureTemplate();
        if (t && (t->rank == CREATURE_ELITE_ELITE || t->rank == CREATURE_ELITE_RAREELITE))
            return int(Arpg::Core::KillKind::Elite);
        return int(Arpg::Core::KillKind::Normal);
    }

    class ArpgCharmsPlayerScript : public PlayerScript
    {
    public:
        ArpgCharmsPlayerScript() : PlayerScript("arpg_charms") { }

        void OnLogin(Player* player) override
        {
            Arpg::M9Settings const m = sArpgConfig.Get().m9;
            if (!m.charmsEnabled || !Arpg::Scaling::IsRealPlayer(player))
                return;
            if (m.charmsGrantPouch)
                Arpg::Charms::EnsurePouch(player);
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_players.erase(player->GetGUID().GetCounter());   // the Player object (and its stats) goes away
        }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (!player->IsInWorld())
                return;
            Arpg::M9Settings const& m = sArpgConfig.Get().m9;
            if (!m.charmsEnabled)
                return;
            uint32 const now = getMSTime();
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_players.find(player->GetGUID().GetCounter());
                if (it == g_players.end())
                {
                    if (!Arpg::Scaling::IsRealPlayer(player))
                        return;   // bots carry no charms; never track them
                }
                PlayerState& st = g_players[player->GetGUID().GetCounter()];
                if (now < st.nextScan)
                    return;
                st.nextScan = now + m.charmScanMs;
            }
            Scan(player);
        }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed)
                return;
            Arpg::Settings const s = sArpgConfig.Get();
            if (!s.m9.charmsEnabled || !s.lootEnabled || !Arpg::Scaling::IsRealPlayer(killer))
                return;
            if (killed->GetEntry() == 1000010)
                return;   // the Treasure Goblin has its own loot
            int const kind = KindOf(killed);
            float const chance = s.m9.charmDrop[kind];
            auto roll = [&](Player* who) -> std::vector<uint32>
            {
                std::vector<uint32> out;
                if (float(rand_chance()) < chance)
                    out.push_back(Arpg::Charms::RandomCharmEntry());
                if (kind == int(Arpg::Core::KillKind::Superunique) && float(rand_chance()) < s.m9.charmUniqueSuperuniquePct &&
                    !Arpg::Charms::HasCharm(who, Arpg::Charms::HeartOfThePandaren))
                    out.push_back(Arpg::Charms::HeartOfThePandaren);
                return out;
            };
            for (Player* m : Arpg::Loot::PersonalRecipients(killer, killed))
                for (uint32 id : roll(m))
                    Arpg::Loot::AddPersonalItem(m, killed, id);
            std::vector<uint32> mine = roll(killer);
            for (uint32 id : mine)
            {
                Arpg::Monsters::AddLootItem(killed->loot, id);
                Rec(killer, "charm drop item=" + std::to_string(id) + " kind=" + std::to_string(kind));
            }
            if (!mine.empty())
                killed->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
        }
    };
}

namespace Arpg::Charms
{
    std::string LoadCharmData()
    {
        std::vector<CharmAffix> affixes;
        std::map<uint32, std::vector<UniqueLine>> uniques;
        std::unordered_map<uint32, std::vector<Line>> lines;
        if (QueryResult r = WorldDatabase.Query("SELECT id, name, kind, what, weight, min_level, lo, hi FROM arpg_charm_affix ORDER BY id"))
            do
            {
                Field* f = r->Fetch();
                CharmAffix a;
                a.id = f[0].GetUInt32();
                a.name = f[1].GetString();
                a.kind = int(f[2].GetUInt8());
                a.what = f[3].GetString();
                a.weight = int(f[4].GetUInt32());
                a.minLevel = int(f[5].GetUInt8());
                a.lo = f[6].GetInt32();
                a.hi = f[7].GetInt32();
                affixes.push_back(a);
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT item, kind, what, lo, hi FROM arpg_charm_unique ORDER BY item, position"))
            do
            {
                Field* f = r->Fetch();
                uniques[f[0].GetUInt32()].push_back({ int(f[1].GetUInt8()), f[2].GetString(), f[3].GetInt32(), f[4].GetInt32() });
            } while (r->NextRow());
        // Lines of charms that no longer exist go away (deleted, sold, destroyed).
        CharacterDatabase.DirectExecute("DELETE c FROM item_instance_arpg_charm c LEFT JOIN item_instance i ON i.guid = c.item_guid WHERE i.guid IS NULL");
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, kind, what, value FROM item_instance_arpg_charm ORDER BY item_guid, position"))
            do
            {
                Field* f = r->Fetch();
                lines[f[0].GetUInt32()].push_back({ int(f[1].GetUInt8()), f[2].GetString(), f[3].GetInt32() });
            } while (r->NextRow());
        ItemTemplate const* ring = nullptr;
        for (auto const& kv : *sObjectMgr->GetItemTemplateStore())
        {
            ItemTemplate const& t = kv.second;
            if (t.InventoryType == INVTYPE_FINGER && t.Quality == ITEM_QUALITY_EPIC && t.ItemLevel >= 400)
            {
                ring = &t;
                break;
            }
        }
        std::lock_guard<std::mutex> l(g_lock);
        g_affixes = affixes;
        g_unique = uniques;
        // Keep lines rolled since startup that the DB query raced with; the DB is the truth for everything else.
        for (auto const& kv : lines)
            g_lines[kv.first] = kv.second;
        g_ringProto = ring;
        return "charms affixes=" + std::to_string(affixes.size()) + " uniques=" + std::to_string(uniques.size()) +
            " items=" + std::to_string(lines.size()) + " ring=" + std::to_string(ring ? ring->ItemId : 0);
    }

    void InstallCharms()
    {
        new ArpgCharmsPlayerScript();
    }

    bool IsCharm(uint32 entry)
    {
        return CharmSize(entry) > 0 || IsUniqueCharm(entry);
    }

    uint32 RandomCharmEntry()
    {
        M9Settings const m = sArpgConfig.Get().m9;
        std::vector<int> w{ m.charmWeight[0], m.charmWeight[1], m.charmWeight[2] };
        int i = Core::PickWeighted(w, urand(0, 0x7FFFFFFF));
        return i == 2 ? GrandCharm : i == 1 ? LargeCharm : SmallCharm;
    }

    bool HasCharm(Player* player, uint32 entry)
    {
        return player && player->HasItemCount(entry, 1, true);
    }

    int RollCharm(Player* player, Item* item, std::string& summary)
    {
        if (!player || !item || !IsCharm(item->GetEntry()))
            return 0;
        uint32 const low = item->GetGUID().GetCounter();
        std::vector<CharmAffix> affixes;
        std::vector<UniqueLine> fixed;
        ItemTemplate const* ring;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (g_lines.count(low))
                return 0;   // rolled already (moved between bags, mailed...)
            affixes = g_affixes;
            auto u = g_unique.find(item->GetEntry());
            if (u != g_unique.end())
                fixed = u->second;
            ring = g_ringProto;
        }
        int const level = std::max(1, Arpg::Loot::LootLevelFor(player));
        uint32 const budget = ring ? Arpg::Loot::BudgetB(ring, uint8(level)).budget : uint32(level * 10);
        std::vector<Line> lines;
        if (IsUniqueCharm(item->GetEntry()))
        {
            for (UniqueLine const& u : fixed)
            {
                uint32 r = urand(0, 9999);
                lines.push_back({ u.kind, u.what, u.kind == 0 ? Core::CharmStatValue(budget, u.lo, u.hi, r) : Core::RangeValue(u.lo, u.hi, r) });
            }
        }
        else
        {
            std::vector<CharmAffix> pool;
            std::vector<int> weights;
            for (CharmAffix const& a : affixes)
                if (level >= a.minLevel)
                {
                    pool.push_back(a);
                    weights.push_back(a.weight);
                }
            std::vector<uint32> rolls{ urand(0, 0x7FFFFFFF), urand(0, 0x7FFFFFFF), urand(0, 0x7FFFFFFF) };
            for (int idx : Core::PickDistinct(weights, Core::CharmLineCount(CharmSize(item->GetEntry())), rolls))
            {
                CharmAffix const& a = pool[size_t(idx)];
                uint32 r = urand(0, 9999);
                lines.push_back({ a.kind, a.what, a.kind == 0 ? Core::CharmStatValue(budget, a.lo, a.hi, r) : Core::RangeValue(a.lo, a.hi, r) });
            }
        }
        if (lines.empty())
            return 0;
        // Tooltip lines: our client patch's display rows in slots 9-12 (the client hides slot 8 on items without a suffix).
        Arpg::Settings const s = sArpgConfig.Get();
        std::vector<uint32> displays;
        uint32 slot = PROP_ENCHANTMENT_SLOT_1;
        for (Line const& l : lines)
        {
            uint32 id = 0;
            if (s.displayEnabled)
            {
                if (l.kind == 0)
                {
                    int ds = Core::DisplayStatFromItemMod(Arpg::Loot::StatModFromName(l.what));
                    Core::DisplayRule rule{ s.displayBase, s.displayStride };
                    id = ds < 0 ? 0 : Core::DisplayEnchantId(rule, Core::DisplayStat(ds), l.value);
                }
                else if (Core::Effect e = Core::EffectFromName(l.what); e != Core::Effect::None)
                    id = Core::EffectDisplayId(s.displayEffectBase, int(e), l.value, false);
            }
            if (id && slot <= PROP_ENCHANTMENT_SLOT_4)
                item->SetEnchantment(EnchantmentSlot(slot++), id, 0, 0);
            else
                id = 0;
            displays.push_back(id);
        }
        if (item->IsInWorld())
            item->SetState(ITEM_CHANGED, player);
        SaveLines(low, lines, displays);
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_lines[low] = lines;
        }
        summary = "lines=" + std::to_string(lines.size());
        for (Line const& l : lines)
            summary += " " + ShortName(l) + "=" + std::to_string(l.value);
        Rec(player, "charm rolled item=" + std::to_string(item->GetEntry()) + " guid=" + std::to_string(low) + " " + summary);
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_players[player->GetGUID().GetCounter()].pendingPlace.insert(low);
        }
        return int(lines.size());
    }

    std::string EnsurePouch(Player* player)
    {
        if (!player)
            return "granted=0";
        if (HasPouch(player))
            return "granted=0";
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
        {
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                continue;
            uint16 dest = 0;
            if (player->CanEquipNewItem(slot, dest, PouchEntry, false) == EQUIP_ERR_OK)
                if (Item* it = player->EquipNewItem(dest, PouchEntry, true))
                {
                    player->SendNewItem(it, 1, true, false, false);
                    return "granted=1 where=bagslot";
                }
        }
        bool mailed = false;
        if (!Arpg::Loot::GiveItem(player, PouchEntry, 1, 0, "Your Charm Pouch", mailed, false))
            return "granted=0 error=create";
        return mailed ? "granted=1 where=mail" : "granted=1 where=bags";
    }

    bool EquipPouch(Player* player, std::string& why)
    {
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
            if (Bag* b = player->GetBagByPos(slot))
                if (IsPouch(b->GetEntry()))
                {
                    why = "equipped slot=" + std::to_string(slot);
                    return true;
                }
        Item* pouch = nullptr;
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END && !pouch; ++slot)
            if (Item* it = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (IsPouch(it->GetEntry()))
                    pouch = it;
        for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END && !pouch; ++bagSlot)
            if (Bag* bag = player->GetBagByPos(bagSlot))
                for (uint32 i = 0; i < bag->GetBagSize() && !pouch; ++i)
                    if (Item* it = bag->GetItemByPos(uint8(i)))
                        if (IsPouch(it->GetEntry()))
                            pouch = it;
        if (!pouch)
        {
            why = "no pouch in the bags";
            return false;
        }
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
            if (!player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                player->SwapItem(pouch->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | slot));
                why = "equipped slot=" + std::to_string(slot);
                return player->GetBagByPos(slot) != nullptr;
            }
        why = "no free bag slot";
        return false;
    }

    bool MoveCharm(Player* player, uint32 itemLow, bool in, std::string& why)
    {
        Item* item = player->GetItemByGuid(ObjectGuid(HighGuid::Item, itemLow));
        if (!item)
        {
            why = "no such item";
            return false;
        }
        uint8 targetBag = NULL_BAG;
        if (in)
        {
            for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
                if (Bag* b = player->GetBagByPos(slot))
                    if (IsPouch(b->GetEntry()))
                        targetBag = slot;
            if (targetBag == NULL_BAG)
            {
                why = "no equipped pouch";
                return false;
            }
        }
        else
            targetBag = INVENTORY_SLOT_BAG_0;
        ItemPosCountVec dest;
        InventoryResult r = player->CanStoreItem(targetBag, NULL_SLOT, dest, item, false);
        if (r != EQUIP_ERR_OK || dest.empty())
        {
            why = "can't store there (error " + std::to_string(uint32(r)) + ")";
            return false;
        }
        player->SwapItem(item->GetPos(), dest.front().pos);
        Scan(player);
        why = std::string(in ? "in" : "out") + " pos=" + std::to_string(dest.front().pos);
        return true;
    }

    void Rescan(Player* player)
    {
        if (player)
            Scan(player);
    }

    std::string Describe(Player* player)
    {
        bool equipped = false;
        CharmsInPouch(player, equipped);
        std::map<std::string, int64> totals;
        size_t active = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_players.find(player->GetGUID().GetCounter());
            if (it != g_players.end())
            {
                active = it->second.applied.size();
                for (auto const& kv : it->second.applied)
                    for (Line const& ln : kv.second.lines)
                        totals[ShortName(ln)] += ln.value;
            }
        }
        std::string out = "charms pouch=" + std::string(HasPouch(player) ? "1" : "0") +
            " equipped=" + (equipped ? "1" : "0") + " active=" + std::to_string(active);
        for (auto const& kv : totals)
            out += " " + kv.first + "=+" + std::to_string(kv.second);
        return out;
    }

    std::string DescribeItem(uint32 itemLow)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_lines.find(itemLow);
        if (it == g_lines.end())
            return "lines=0";
        std::string out = "lines=" + std::to_string(it->second.size());
        for (Line const& ln : it->second)
            out += " " + ShortName(ln) + "=" + std::to_string(ln.value);
        return out;
    }

    // ---- m23-bag-upgrades ----------------------------------------------------------------------------------------------
    namespace
    {
        std::mutex g_tierLock;
        std::unordered_map<uint32, BagTier> g_tiers;   // entry -> tier
    }

    std::string LoadBagTiers()
    {
        std::unordered_map<uint32, BagTier> tiers;
        uint32 bad = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT entry, track, tier, slots, charm_slots, cost FROM arpg_bag_tier"))
            do
            {
                Field* f = r->Fetch();
                BagTier t;
                t.entry = f[0].GetUInt32();
                t.pouch = f[1].GetString() == "pouch";
                t.tier = f[2].GetUInt32();
                t.slots = f[3].GetUInt32();
                t.charmSlots = f[4].GetUInt32();
                t.cost = f[5].GetUInt32();
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(t.entry);
                if (!proto || proto->ContainerSlots != t.slots || t.slots > MAX_BAG_SIZE || t.charmSlots >= t.slots)
                {
                    TC_LOG_ERROR("server.loading", "[ARPG] arpg_bag_tier entry %u skipped: item missing or ContainerSlots != slots", t.entry);
                    ++bad;
                    continue;
                }
                tiers[t.entry] = t;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_tierLock);
        g_tiers = std::move(tiers);
        return "bag tiers=" + std::to_string(g_tiers.size()) + (bad ? " bad=" + std::to_string(bad) : "");
    }

    BagTier const* GetBagTier(uint32 entry)
    {
        std::lock_guard<std::mutex> l(g_tierLock);
        auto it = g_tiers.find(entry);
        return it == g_tiers.end() ? nullptr : &it->second;
    }

    BagTier const* NextBagTier(BagTier const& t)
    {
        std::lock_guard<std::mutex> l(g_tierLock);
        for (auto const& kv : g_tiers)
            if (kv.second.pouch == t.pouch && kv.second.tier == t.tier + 1)
                return &kv.second;
        return nullptr;
    }

    BagTier const* FirstBagTier(bool pouch)
    {
        std::lock_guard<std::mutex> l(g_tierLock);
        for (auto const& kv : g_tiers)
            if (kv.second.pouch == pouch && kv.second.tier == 1)
                return &kv.second;
        return nullptr;
    }

    bool IsPouch(uint32 entry)
    {
        if (entry == PouchEntry)
            return true;
        BagTier const* t = GetBagTier(entry);
        return t && t->pouch;
    }

    bool HasPouch(Player* player)
    {
        if (!player)
            return false;
        if (player->HasItemCount(PouchEntry, 1, true))
            return true;
        std::vector<uint32> entries;
        {
            std::lock_guard<std::mutex> l(g_tierLock);
            for (auto const& kv : g_tiers)
                if (kv.second.pouch)
                    entries.push_back(kv.first);
        }
        for (uint32 e : entries)
            if (player->HasItemCount(e, 1, true))
                return true;
        return false;
    }

    namespace
    {
        // Puts `fresh` where `old` is, moves the contents over slot by slot and destroys the emptied old bag. A new object on
        // purpose: the client keeps the size a bag had when it first saw it, even when the same bag is destroyed and sent again
        // (owner 2026-12-29: 32 -> 36 slots, items in the new slots invisible until a relog). Returns the items moved.
        uint32 ReplaceBag(Player* player, Bag* old, Bag* fresh)
        {
            uint16 const pos = old->GetPos();
            uint8 const inBag = uint8(pos >> 8), slot = uint8(pos & 255);
            std::vector<std::pair<uint8, Item*>> contents;
            if (inBag == INVENTORY_SLOT_BAG_0)      // only a bag in a bag slot can hold anything
                for (uint32 i = 0; i < old->GetBagSize(); ++i)
                    if (Item* it = old->GetItemByPos(uint8(i)))
                    {
                        contents.emplace_back(uint8(i), it);
                        player->RemoveItem(slot, uint8(i), false);
                    }
            bool const locked = Arpg::Loot::IsItemLocked(old->GetGUID().GetCounter());
            if (locked)
                Arpg::Loot::SetItemLocked(player, old, false);
            if (old->IsSoulBound())
                fresh->SetBinding(true);
            player->DestroyItem(inBag, slot, true);
            if (Player::IsEquipmentPos(pos))
                player->EquipItem(pos, fresh, true);
            else
                player->StoreItem({ ItemPosCount(pos, 1) }, fresh, true);
            for (auto const& kv : contents)
                player->StoreItem({ ItemPosCount(uint16((slot << 8) | kv.first), kv.second->GetCount()) }, kv.second, true);
            if (locked)
                Arpg::Loot::SetItemLocked(player, fresh, true);
            return uint32(contents.size());
        }

        void SaveBags(Player* player)
        {
            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
            player->SaveInventoryAndGoldToDB(trans);
            CharacterDatabase.CommitTransaction(trans);
        }
    }

    bool UpgradeBag(Player* player, Item* item, std::string& why)
    {
        BagTier const* cur = item ? GetBagTier(item->GetEntry()) : nullptr;
        Bag* bag = item ? item->ToBag() : nullptr;
        if (!cur || !bag)
        {
            why = "not an upgradable bag";
            return false;
        }
        BagTier const* next = NextBagTier(*cur);
        if (!next)
        {
            why = "already at the top tier";
            return false;
        }
        uint32 const have = player->GetItemCount(EssenceEntry);
        if (have < next->cost)
        {
            why = "needs " + std::to_string(next->cost) + " Salvaged Essence (you have " + std::to_string(have) + ")";
            return false;
        }
        Item* created = Item::CreateItem(next->entry, 1, player);
        Bag* fresh = created ? created->ToBag() : nullptr;
        if (!fresh || fresh->GetBagSize() < bag->GetBagSize())
        {
            delete created;
            why = "could not create the upgraded bag";
            return false;
        }
        if (next->cost)
            player->DestroyItemCount(EssenceEntry, next->cost, true);
        uint32 const from = bag->GetEntry();
        uint32 const moved = ReplaceBag(player, bag, fresh);
        SaveBags(player);
        Scan(player);
        why = "upgraded from=" + std::to_string(from) + " to=" + std::to_string(next->entry) + " tier=" + std::to_string(next->tier) +
            " slots=" + std::to_string(next->slots) + " charm=" + std::to_string(next->charmSlots) + " cost=" + std::to_string(next->cost) +
            " moved=" + std::to_string(moved);
        Rec(player, "bag " + why);
        return true;
    }

    bool BuyEssenceBag(Player* player, std::string& why)
    {
        BagTier const* t = FirstBagTier(false);
        if (!t)
        {
            why = "no Essence Bag tiers loaded";
            return false;
        }
        uint32 const have = player->GetItemCount(EssenceEntry);
        if (have < t->cost)
        {
            why = "needs " + std::to_string(t->cost) + " Salvaged Essence (you have " + std::to_string(have) + ")";
            return false;
        }
        Item* got = nullptr;
        std::string where;
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END && !got; ++slot)
        {
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                continue;
            uint16 dest = 0;
            if (player->CanEquipNewItem(slot, dest, t->entry, false) == EQUIP_ERR_OK)
                if ((got = player->EquipNewItem(dest, t->entry, true)))
                    where = "bagslot=" + std::to_string(slot);
        }
        if (!got)
        {
            ItemPosCountVec dest;
            if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, t->entry, 1) != EQUIP_ERR_OK)
            {
                why = "no free bag slot and no room in the bags";
                return false;
            }
            got = player->StoreNewItem(dest, t->entry, true);
            where = "bags";
        }
        if (!got)
        {
            why = "could not create the bag";
            return false;
        }
        if (t->cost)
            player->DestroyItemCount(EssenceEntry, t->cost, true);
        player->SendNewItem(got, 1, true, false, false);
        SaveBags(player);
        why = "bought entry=" + std::to_string(t->entry) + " slots=" + std::to_string(t->slots) + " cost=" + std::to_string(t->cost) + " " + where;
        Rec(player, "bag " + why);
        return true;
    }

    std::string DescribeBags(Player* player)
    {
        std::string out = "bags essences=" + std::to_string(player->GetItemCount(EssenceEntry));
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
            if (Bag* b = player->GetBagByPos(slot))
            {
                BagTier const* t = GetBagTier(b->GetEntry());
                out += " bag" + std::to_string(slot) + "=" + std::to_string(b->GetEntry()) + ":t" + std::to_string(t ? t->tier : 0) + ":" +
                    std::to_string(b->GetBagSize()) + "/" + std::to_string(t ? t->charmSlots : 0) + ":used" + std::to_string(b->GetBagSize() - b->GetFreeSlots());
            }
        return out;
    }
}
