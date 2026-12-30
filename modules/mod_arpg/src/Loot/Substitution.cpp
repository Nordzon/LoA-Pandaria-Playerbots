#include "Loot/Substitution.h"
#include "Loot/AffixRoller.h"
#include "Loot/Blanks.h"
#include "Character/Gathering.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/LootSubstitution.h"
#include "Loot/ZoneLevels.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "Log.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"

#include <map>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
    std::mutex g_lock;

    uint32 NormalInvTypeOf(uint32 inv)
    {
        return inv == INVTYPE_ROBE ? uint32(INVTYPE_CHEST) : inv;   // robes and chests are the same slot
    }
    // key (class, subclass, normalised inventory type, quality) -> candidates
    std::unordered_map<uint64, std::vector<Arpg::Core::SubstituteCandidate>> g_index;
    // Spec pass: key (armour subclass or 0 for weapons, normalised inventory type, quality) -> candidates with their main stat.
    std::unordered_map<uint64, std::vector<Arpg::Core::SubstituteCandidate>> g_byStat;

    std::map<int, std::vector<int>> g_blueItemLevels;   // m60: required level -> item levels of the blue candidates

    // Resistances do next to nothing in 5.4: such gear is only worth its other stats, so it is never a pick of ours (m60).
    bool HasResistance(ItemTemplate const* p)
    {
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            if (p->ItemStat[i].ItemStatType >= ITEM_MOD_FIRE_RESISTANCE && p->ItemStat[i].ItemStatType <= ITEM_MOD_ARCANE_RESISTANCE &&
                p->ItemStat[i].ItemStatValue > 0)
                return true;
        return false;
    }

    // Armour pieces that come in cloth/leather/mail/plate (cloaks, jewellery, shields, off-hands keep their own type).
    bool TypedArmour(ItemTemplate const* p)
    {
        if (p->Class != ITEM_CLASS_ARMOR || p->SubClass < ITEM_SUBCLASS_ARMOR_CLOTH || p->SubClass > ITEM_SUBCLASS_ARMOR_PLATE)
            return false;
        switch (p->InventoryType)
        {
            case INVTYPE_HEAD: case INVTYPE_SHOULDERS: case INVTYPE_CHEST: case INVTYPE_ROBE: case INVTYPE_WAIST:
            case INVTYPE_LEGS: case INVTYPE_FEET: case INVTYPE_WRISTS: case INVTYPE_HANDS: return true;
            default: return false;
        }
    }

    uint32 ItemMainStat(ItemTemplate const* p)
    {
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            uint32 t = p->ItemStat[i].ItemStatType;
            if ((t == ITEM_MOD_AGILITY || t == ITEM_MOD_STRENGTH || t == ITEM_MOD_INTELLECT) && p->ItemStat[i].ItemStatValue > 0)
                return t;
        }
        return 0;
    }

    uint64 StatKey(ItemTemplate const* p, uint32 armourSubclass)
    {
        uint32 sub = p->Class == ITEM_CLASS_WEAPON ? 0u : armourSubclass;
        return (uint64(p->Class) << 56) | (uint64(sub) << 40) | (uint64(NormalInvTypeOf(p->InventoryType)) << 8) | uint64(p->Quality);
    }

    uint32 NormalInvType(uint32 inv)
    {
        return NormalInvTypeOf(inv);
    }

    uint64 Key(uint32 cls, uint32 subclass, uint32 inv, uint32 quality)
    {
        return (uint64(cls) << 48) | (uint64(subclass) << 32) | (uint64(NormalInvType(inv)) << 8) | uint64(quality);
    }

    bool Eligible(ItemTemplate const* p)
    {
        return p && (p->Class == ITEM_CLASS_WEAPON || p->Class == ITEM_CLASS_ARMOR) && p->Quality >= ITEM_QUALITY_UNCOMMON &&
            p->Quality <= ITEM_QUALITY_EPIC && p->RequiredLevel >= 1 && p->InventoryType != INVTYPE_NON_EQUIP;
    }

    // Spec pass: an item of the same slot and quality at the loot level, of the class's armour type and the wanted main stat.
    uint32 SpecPick(Player* player, ItemTemplate const* proto, int lootLevel, int bucket, std::string& why)
    {
        std::vector<uint32_t> stats = Arpg::Core::ClassMainStats(int(player->GetClass()));
        uint32 const specStat = Arpg::Loot::SpecMainStat(player);
        uint32 stat = specStat;
        if (bucket == 1)   // another spec of the class: one of the class's other main stats (single-stat classes: the same)
        {
            std::vector<uint32_t> other;
            for (uint32_t st : stats)
                if (st != specStat)
                    other.push_back(st);
            if (!other.empty())
                stat = other[urand(0, uint32(other.size() - 1))];
        }
        uint32 const armour = TypedArmour(proto) ? Arpg::Core::ClassArmorSubclass(int(player->GetClass()), lootLevel)
                                                 : (proto->Class == ITEM_CLASS_ARMOR ? proto->SubClass : 0u);
        bool const typeOk = !TypedArmour(proto) || proto->SubClass == armour;
        if (typeOk && ItemMainStat(proto) == stat)
            return 0;   // already fits; the level rule below may still swap it
        std::vector<Arpg::Core::SubstituteCandidate> c;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_byStat.find(StatKey(proto, armour));
            if (it != g_byStat.end())
                for (auto const& cand : it->second)
                    if (cand.mainStat == stat)
                        c.push_back(cand);
        }
        uint32 pick = Arpg::Core::PickSubstitute(c, lootLevel, [](uint32 n) { return n ? urand(0, n - 1) : 0u; });
        if (!pick || pick == proto->ItemId)
        {
            // No real item of that type and stat at this level (low-level blues / epics hardly exist): its blank, the
            // down-scaled copies included (m10-quest-loot, owner 2026-11-29 "item that my toon cannot wear").
            uint32 const sub = TypedArmour(proto) ? armour : proto->SubClass;
            uint32 const blank = Arpg::Loot::BlankFor(proto->InventoryType, proto->Class, sub, proto->Quality, lootLevel, stat);
            ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
            if (!bp || blank == proto->ItemId || int(bp->RequiredLevel) > lootLevel)
                return 0;   // only a blank at or below the loot level (plate starts at 40)
            why = std::string(bucket == 0 ? "spec" : "class") + " blank stat=" + std::to_string(stat) + " armour=" +
                std::to_string(armour) + " loot level " + std::to_string(lootLevel);
            return blank;
        }
        why = std::string(bucket == 0 ? "spec" : "class") + " stat=" + std::to_string(stat) + " armour=" + std::to_string(armour) +
            " loot level " + std::to_string(lootLevel);
        return pick;
    }

    // m76 (owner 2026-12-30: every one-hander was the same item level 62 hammer at 70): the picks above go by required level only.
    // A blue / purple far below a usual blue of the loot level becomes the blank of its slot and main stat. 0 = no better one.
    uint32 Stronger(Player* player, ItemTemplate const* dropped, uint32 chosen, std::string& why)
    {
        ItemTemplate const* p = sObjectMgr->GetItemTemplate(chosen);
        if (!p || p->Quality < ITEM_QUALITY_RARE || !Arpg::Scaling::IsRealPlayer(player) || Arpg::Loot::IsBlank(chosen))
            return 0;
        int const level = Arpg::Loot::LootLevelFor(player);
        if (!Arpg::Core::TooWeak(int(p->ItemLevel), Arpg::Loot::TypicalBlueItemLevel(level), sArpgConfig.Get().lootWeakPct))
            return 0;
        uint32 const stat = ItemMainStat(p) ? ItemMainStat(p) : Arpg::Loot::SpecMainStat(player);
        // Blanks have one-handers only, no main-hand / off-hand kinds.
        bool const hand = p->Class == ITEM_CLASS_WEAPON && (p->InventoryType == INVTYPE_WEAPONMAINHAND || p->InventoryType == INVTYPE_WEAPONOFFHAND);
        uint32 const inv = hand ? uint32(INVTYPE_WEAPON) : p->InventoryType;
        // The weapon type that dropped first (variety), if it comes with that main stat; else the type of the weak pick.
        for (uint32 sub : { p->Class == ITEM_CLASS_WEAPON ? dropped->SubClass : p->SubClass, p->SubClass })
        {
            uint32 const blank = Arpg::Loot::BlankFor(inv, p->Class, sub, p->Quality, level, stat);
            ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
            if (!bp || int(bp->RequiredLevel) > level || bp->ItemLevel <= p->ItemLevel || (sub != p->SubClass && ItemMainStat(bp) != stat))
                continue;
            why += ", too weak: " + std::to_string(chosen) + " ilvl " + std::to_string(p->ItemLevel) + " -> blank ilvl " + std::to_string(bp->ItemLevel);
            return blank;
        }
        return 0;
    }

    // The core of the swap: 0 = keep the item.
    uint32 ChooseByLevel(Player* player, ItemTemplate const* proto, std::string& why)
    {
        Arpg::Settings s = sArpgConfig.Get();
        if (!Eligible(proto))
        {
            why = "not an equippable green/blue/epic";
            return 0;
        }
        int lootLevel = Arpg::Loot::LootLevelFor(player);
        if (Arpg::Scaling::IsRealPlayer(player) && (s.m9.specDropPct > 0 || s.m9.classDropPct > 0))
        {
            int bucket = Arpg::Core::SpecBucket(urand(0, 99), s.m9.specDropPct, s.m9.classDropPct);
            // The "as dropped" share only keeps gear the class can wear (owner 2026-11-29): another armour type goes
            // through the class pass instead.
            if (bucket == 2 && TypedArmour(proto) &&
                proto->SubClass != Arpg::Core::ClassArmorSubclass(int(player->GetClass()), int(player->GetLevel())))
                bucket = 1;
            if (bucket < 2)
                if (uint32 pick = SpecPick(player, proto, lootLevel, bucket, why))
                    return pick;
        }
        // Above the player's level (a level-60 epic off a low-level rare): always swapped down, never kept unwearable
        // (owner 2026-11-29 "item that my toon cannot wear").
        bool const tooHigh = Arpg::Scaling::IsRealPlayer(player) && int(proto->RequiredLevel) > int(player->GetLevel());
        if (!tooHigh && !Arpg::Core::ShouldSubstitute(int(proto->RequiredLevel), lootLevel, s.lootSubstituteGap))
        {
            why = "close enough to loot level " + std::to_string(lootLevel);
            return 0;
        }
        std::vector<Arpg::Core::SubstituteCandidate> c;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_index.find(Key(proto->Class, proto->SubClass, proto->InventoryType, proto->Quality));
            if (it != g_index.end())
                c = it->second;
        }
        uint32 pick = Arpg::Core::PickSubstitute(c, lootLevel, [](uint32 n) { return n ? urand(0, n - 1) : 0u; });
        if ((!pick || pick == proto->ItemId) && tooHigh)
        {
            // No real one at this level: the blank of the same type (down-scaled blues / epics included).
            // Typed armour takes the class's armour type at this level (no plate below 40).
            uint32 const sub = TypedArmour(proto) ? Arpg::Core::ClassArmorSubclass(int(player->GetClass()), lootLevel)
                                                  : proto->SubClass;
            uint32 const blank = Arpg::Loot::BlankFor(proto->InventoryType, proto->Class, sub, proto->Quality, lootLevel,
                Arpg::Loot::SpecMainStat(player));
            ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
            if (bp && int(bp->RequiredLevel) <= lootLevel)
            {
                why = "above level " + std::to_string(player->GetLevel()) + ": blank, loot level " + std::to_string(lootLevel);
                return blank;
            }
        }
        if (!pick || pick == proto->ItemId)
        {
            why = "no closer candidate for loot level " + std::to_string(lootLevel);
            return 0;
        }
        why = (tooHigh ? "above level, " : "") + std::string("loot level ") + std::to_string(lootLevel);
        return pick;
    }

    // The swap, then the check that the result is worth a drop at this level (m76).
    uint32 Choose(Player* player, ItemTemplate const* proto, std::string& why)
    {
        uint32 const to = ChooseByLevel(player, proto, why);
        if (!Eligible(proto))
            return to;
        uint32 const better = Stronger(player, proto, to ? to : proto->ItemId, why);
        return better ? better : to;
    }

    void LootFilledHook(Loot* loot, Player* owner)
    {
        if (!loot || !owner || !sArpgConfig.Get().lootEnabled)
            return;
        if (!Arpg::Scaling::IsRealPlayer(owner) && !sArpgConfig.Get().affixBotItems)
            return;   // bots' loot stays vanilla
        Arpg::Character::LevelUpMaterials(loot, owner);    // scaled monsters: leather / cloth of their level (m63)
        Arpg::Character::DowngradeGatherLoot(loot, owner); // above-skill nodes / skins: materials of your level
        Arpg::Character::MultiplyMaterials(loot, owner);   // 2-4x trade goods (Character/Gathering)
        Arpg::Character::AddNextTier(loot, owner);         // + 1-4 of the next tier's material (m10b)
        for (LootItem& li : loot->items)
        {
            if (li.type != 0 || li.needs_quest)
                continue;
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(li.itemid);
            std::string why;
            if (uint32 to = Choose(owner, proto, why))
            {
                Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "substitute from=" + std::to_string(li.itemid) +
                    " to=" + std::to_string(to) + " " + why);
                li.itemid = to;
                li.randomSuffix = 0;          // candidates never have Blizzard random stats
                li.randomPropertyId = 0;
            }
        }
        // Roll at loot time (owner 2026-11-22): chests and containers are planned here; creature corpses by the last kill script
        // (it knows Champion kills and owed Uniques), see Arpg::Loot::InstallLootPlanner.
        if (loot->sourceTypeId == TYPEID_GAMEOBJECT)
            Arpg::Loot::PlanLoot(owner, *loot, ItemPickupSourceType::GameObjectLoot, loot->sourceEntry, false);
        else if (loot->sourceTypeId == TYPEID_ITEM || loot->sourceTypeId == TYPEID_CONTAINER)
            Arpg::Loot::PlanLoot(owner, *loot, ItemPickupSourceType::ItemLoot, loot->sourceEntry, false);
    }
}

namespace Arpg::Loot
{
    std::string LoadSubstitutionIndex()
    {
        std::unordered_set<uint32> drops;
        for (char const* table : { "creature_loot_template", "reference_loot_template", "gameobject_loot_template" })
            if (QueryResult r = WorldDatabase.PQuery("SELECT DISTINCT item FROM %s", table))
                do
                    drops.insert(r->Fetch()[0].GetUInt32());
                while (r->NextRow());

        std::unordered_map<uint64, std::vector<Core::SubstituteCandidate>> index, byStat;
        std::map<int, std::vector<int>> blues;
        size_t n = 0;
        for (auto const& kv : *sObjectMgr->GetItemTemplateStore())
        {
            ItemTemplate const& p = kv.second;
            if (!Eligible(&p) || !drops.count(p.ItemId) || p.RandomProperty || p.RandomSuffix || p.ScalingStatDistribution)
                continue;
            if (HasResistance(&p))
                continue;
            if (p.AllowableClass != -1 && p.AllowableClass != 0)
                continue;             // class-restricted (tier tokens, class items)
            std::string const& name = p.Name1;
            if (name.find("Test") != std::string::npos || name.find("Deprecated") != std::string::npos ||
                name.find("[PH]") != std::string::npos || name.rfind("OLD", 0) == 0 || name.find("Monster -") != std::string::npos)
                continue;
            index[Key(p.Class, p.SubClass, p.InventoryType, p.Quality)].push_back({ p.ItemId, int(p.RequiredLevel) });
            if (p.Quality == ITEM_QUALITY_RARE)
                blues[int(p.RequiredLevel)].push_back(int(p.ItemLevel));
            if (uint32 st = ItemMainStat(&p))
                byStat[StatKey(&p, p.Class == ITEM_CLASS_ARMOR ? p.SubClass : 0u)].push_back({ p.ItemId, int(p.RequiredLevel), st });
            ++n;
        }
        std::lock_guard<std::mutex> l(g_lock);
        g_index = std::move(index);
        g_byStat = std::move(byStat);
        g_blueItemLevels = std::move(blues);
        std::string msg = "substitution candidates=" + std::to_string(n) + " groups=" + std::to_string(g_index.size());
        TC_LOG_INFO("server.loading", "mod_arpg: %s", msg.c_str());
        return msg;
    }

    void InstallSubstitution()
    {
        ArpgHooks::LootFilled = &LootFilledHook;
    }

    uint32 FindBaseItem(uint32 inventoryType, uint32 armorSubclass, uint32 quality, int level, uint32 weaponMask)
    {
        std::vector<Core::SubstituteCandidate> c;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (auto const& kv : g_index)
            {
                uint32 cls = uint32(kv.first >> 48), sub = uint32((kv.first >> 32) & 0xFFFF);
                uint32 inv = uint32((kv.first >> 8) & 0xFFFFFF), q = uint32(kv.first & 0xFF);
                if (inv != NormalInvType(inventoryType) || q != quality)
                    continue;
                if (armorSubclass && !(cls == ITEM_CLASS_ARMOR && sub == armorSubclass))
                    continue;
                if (weaponMask && !(cls == ITEM_CLASS_WEAPON && (weaponMask & (1u << sub))))
                    continue;
                c.insert(c.end(), kv.second.begin(), kv.second.end());
            }
        }
        return Core::PickSubstitute(c, level, [](uint32 n) { return n ? urand(0, n - 1) : 0u; });
    }

    int TypicalBlueItemLevel(int level)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return Core::TypicalItemLevel(g_blueItemLevels, level, 5);
    }

    uint32 StrongPurple(Player* player, uint32 itemId)
    {
        ItemTemplate const* p = sObjectMgr->GetItemTemplate(itemId);
        if (!player || !p || p->Quality != ITEM_QUALITY_EPIC || !sArpgConfig.Get().lootStrongPurples)
            return itemId;
        int const level = LootLevelFor(player);
        if (int(p->ItemLevel) >= TypicalBlueItemLevel(level))
            return itemId;
        uint32 const stat = ItemMainStat(p);
        uint32 const blank = BlankFor(p->InventoryType, p->Class, p->SubClass, p->Quality, level, stat ? stat : SpecMainStat(player));
        ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
        if (!bp || int(bp->RequiredLevel) > level || bp->ItemLevel <= p->ItemLevel)
            return 0;
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "strong purple from=" + std::to_string(itemId) + " ilvl=" +
            std::to_string(p->ItemLevel) + " to=" + std::to_string(blank) + " ilvl=" + std::to_string(bp->ItemLevel));
        return blank;
    }

    uint32 SubstituteFor(Player* player, uint32 itemId, std::string& why)
    {
        return Choose(player, sObjectMgr->GetItemTemplate(itemId), why);
    }
}
