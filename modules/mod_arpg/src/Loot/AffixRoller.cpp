#include "Loot/AffixRoller.h"
#include "Charms/Charms.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/AffixRoll.h"
#include "Core/AffixValue.h"
#include "Core/DisplayEnchant.h"
#include "Core/AffixEffects.h"
#include "Loot/AffixEffects.h"
#include "Loot/Exotic.h"
#include "Loot/ZoneLevels.h"
#include "Loot/BossPity.h"
#include "Loot/Crafting.h"
#include "Loot/Blanks.h"
#include "Core/Blanks.h"
#include "Loot/LootBeam.h"
#include "Loot/LootFilter.h"
#include "Monsters/Champions.h"
#include "Dungeons/InstanceScaling.h"
#include "Paragon/Paragon.h"
#include "Character/Difficulty.h"
#include "Core/Pity.h"
#include "Map.h"
#include "Loot/Uniques.h"
#include "Loot/Budget.h"
#include "Loot/NativeEnchants.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "ItemEnchantmentMgr.h"
#include "Creature.h"
#include "LootMgr.h"
#include "ScriptMgr.h"
#include "Timer.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"

#include <cmath>
#include <deque>
#include <map>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    // Slot-group bits: must match modules/mod_arpg/sql/tools/gen_affix_sql.py
    enum : uint32
    {
        G_WEAPON = 1 << 0, G_OFFHAND = 1 << 1, G_HEAD = 1 << 2, G_SHOULDER = 1 << 3, G_CHEST = 1 << 4, G_WRIST = 1 << 5,
        G_HANDS = 1 << 6, G_WAIST = 1 << 7, G_LEGS = 1 << 8, G_FEET = 1 << 9, G_NECK = 1 << 10, G_FINGER = 1 << 11, G_BACK = 1 << 12,
        G_SHIELD = 1 << 13,   // m41: on top of G_OFFHAND, for affixes that books and orbs must not get
    };

    struct AffixInfo
    {
        Arpg::Core::AffixDef def;
        std::string name;
        std::string effect;
        std::string unit;        // "B", "pct", "flag"
        uint8 materialMask = 0;  // 1 cloth, 2 leather, 4 mail, 8 plate; 0 = any
        uint8 itemStat = 0;      // 0 = any item; else only items that carry this ITEM_MOD stat (5 = Intellect: caster lines)
    };

    std::mutex g_lock;
    std::vector<AffixInfo> g_affixes;

    // Caster lines (item_stat 5) only on items that carry Intellect; 0 = any item.
    bool ItemCarriesStat(ItemTemplate const* proto, uint8 stat)
    {
        if (!stat)
            return true;
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            if (proto->ItemStat[i].ItemStatType == stat && proto->ItemStat[i].ItemStatValue > 0)
                return true;
        return false;
    }
    std::map<std::pair<uint32, int>, Arpg::Core::TierRange> g_ranges;    // (affix, tier) -> range
    std::vector<Arpg::Core::TierRule> g_tiers;
    std::unordered_map<uint32, int> g_botRoll;   // bot guid -> tier offset for its next roll (party gear)
    std::unordered_map<uint64, uint64> g_lastItem;                      // player guid -> item guid
    std::map<std::pair<uint32, int32>, std::deque<Arpg::Loot::RollPlan>> g_plans;   // (item id, suffix id) -> loot plans
    std::vector<Arpg::Core::AscendedRule> g_ascended;    // T6-T8 gates (arpg_ascended_tier)
    std::map<int, int> g_ascendedPct;                    // tier -> % of the T5 range
    std::unordered_map<uint64, int> g_testRaidTier;      // player guid -> raid tier for the next roll (tests)

    // The raid tier the character's next drop counts for: the map's (arpg_raid_tier) or a test override.
    int RaidTierForRoll(Player* player)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_testRaidTier.find(player->GetGUID().GetCounter());
            if (it != g_testRaidTier.end())
            {
                int t = it->second;
                g_testRaidTier.erase(it);
                return t;
            }
        }
        Map* map = player->GetMap();
        return map && map->IsRaid() ? Arpg::Dungeons::RaidTierOf(map->GetId()) : 0;
    }
    std::unordered_map<uint32, std::vector<Arpg::Loot::StatLine>> g_itemStats; // item guid -> flat stat affixes
    std::unordered_map<uint32, std::vector<Arpg::Loot::EffectLine>> g_itemEffects; // item guid -> effect affixes

    uint32 SlotGroup(ItemTemplate const* p)
    {
        switch (p->InventoryType)
        {
            case INVTYPE_HEAD: return G_HEAD;
            case INVTYPE_NECK: return G_NECK;
            case INVTYPE_SHOULDERS: return G_SHOULDER;
            case INVTYPE_CHEST: case INVTYPE_ROBE: return G_CHEST;
            case INVTYPE_WAIST: return G_WAIST;
            case INVTYPE_LEGS: return G_LEGS;
            case INVTYPE_FEET: return G_FEET;
            case INVTYPE_WRISTS: return G_WRIST;
            case INVTYPE_HANDS: return G_HANDS;
            case INVTYPE_FINGER: return G_FINGER;
            case INVTYPE_CLOAK: return G_BACK;
            case INVTYPE_WEAPON: case INVTYPE_2HWEAPON: case INVTYPE_WEAPONMAINHAND: case INVTYPE_RANGED:
            case INVTYPE_RANGEDRIGHT: case INVTYPE_THROWN: return G_WEAPON;
            case INVTYPE_SHIELD: case INVTYPE_WEAPONOFFHAND: case INVTYPE_HOLDABLE: return G_OFFHAND;
            default: return 0; // shirts, tabards, trinkets, bags...: no affixes in v1
        }
    }

    // The bits an affix's slot_mask is checked against: the slot group, plus G_SHIELD for a shield.
    uint32 SlotBits(ItemTemplate const* p)
    {
        return SlotGroup(p) | (p->InventoryType == INVTYPE_SHIELD ? uint32(G_SHIELD) : 0u);
    }

    uint8 Material(ItemTemplate const* p)
    {
        if (p->Class != ITEM_CLASS_ARMOR)
            return 0;
        switch (p->SubClass)
        {
            case ITEM_SUBCLASS_ARMOR_CLOTH: return 1;
            case ITEM_SUBCLASS_ARMOR_LEATHER: return 2;
            case ITEM_SUBCLASS_ARMOR_MAIL: return 4;
            case ITEM_SUBCLASS_ARMOR_PLATE: return 8;
            default: return 0;
        }
    }

    // Main stat of the player's spec (smart loot). MoP spec ids; class fallback below level 10 (no spec yet).
    uint32 MainStat(Player* p)
    {
        switch (p->GetTalentSpecialization())
        {
            case 71: case 72: case 73: case 66: case 70: case 250: case 251: case 252: return ITEM_MOD_STRENGTH;
            case 253: case 254: case 255: case 259: case 260: case 261: case 263: case 268: case 269: case 103: case 104:
                return ITEM_MOD_AGILITY;
            case 65: case 256: case 257: case 258: case 262: case 264: case 62: case 63: case 64: case 265: case 266: case 267:
            case 270: case 102: case 105: return ITEM_MOD_INTELLECT;
            default: break;
        }
        switch (p->GetClass())
        {
            case CLASS_WARRIOR: case CLASS_PALADIN: case CLASS_DEATH_KNIGHT: return ITEM_MOD_STRENGTH;
            case CLASS_HUNTER: case CLASS_ROGUE: case CLASS_MONK: return ITEM_MOD_AGILITY;
            default: return ITEM_MOD_INTELLECT;
        }
    }

    // Affix effect -> core stat for flat (B) affixes (used for native display; m2 4.1d applies them).
    uint32 EffectStat(std::string const& e)
    {
        static std::map<std::string, uint32> const m =
        {
            { "strength", ITEM_MOD_STRENGTH }, { "agility", ITEM_MOD_AGILITY }, { "intellect", ITEM_MOD_INTELLECT },
            { "stamina", ITEM_MOD_STAMINA }, { "spirit", ITEM_MOD_SPIRIT }, { "crit_rating", ITEM_MOD_CRIT_RATING },
            { "haste_rating", ITEM_MOD_HASTE_RATING }, { "mastery_rating", ITEM_MOD_MASTERY_RATING },
            { "hit_rating", ITEM_MOD_HIT_RATING }, { "expertise_rating", ITEM_MOD_EXPERTISE_RATING },
            { "dodge_rating", ITEM_MOD_DODGE_RATING }, { "parry_rating", ITEM_MOD_PARRY_RATING },
            { "spell_power", ITEM_MOD_SPELL_POWER },
        };
        auto it = m.find(e);
        return it == m.end() ? 0 : it->second;
    }

    bool SourceRolls(ItemPickupSourceType s)
    {
        switch (s)
        {
            case ItemPickupSourceType::CreatureLoot: case ItemPickupSourceType::GameObjectLoot: case ItemPickupSourceType::ItemLoot:
            case ItemPickupSourceType::QuestReward: case ItemPickupSourceType::Spell: case ItemPickupSourceType::CreatureMail:
            case ItemPickupSourceType::Command:
                return true;
            default:
                return false;
        }
    }

    void PickupHook(Player* player, Item* item, ItemPickupSourceType source, uint32 sourceId)
    {
        // m10-quest-loot: a gear reward becomes its blank at your level - queued, swapped and rolled on the next update
        if (source == ItemPickupSourceType::QuestReward && Arpg::Loot::QueueQuestReward(player, item))
            return;
        Arpg::Loot::ApplyPickupRoll(player, item, source, sourceId);
    }
}

namespace Arpg::Loot
{
    namespace { thread_local int t_questRoll = 0; }
    QuestRollScope::QuestRollScope() { ++t_questRoll; }
    QuestRollScope::~QuestRollScope() { --t_questRoll; }
    bool InQuestRoll() { return t_questRoll > 0; }

    void ApplyPickupRoll(Player* player, Item* item, ItemPickupSourceType source, uint32 sourceId)
    {
        std::string why;
        if (item && Arpg::Charms::IsCharm(item->GetEntry()))   // m9: charms roll their own lines
        {
            Arpg::Charms::RollCharm(player, item, why);
            return;
        }
        // Rolled when the loot was made (the loot window showed its name): apply exactly that plan.
        int32 rp = item ? item->GetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID) : 0;
        Arpg::Loot::RollPlan plan;
        if (rp < 0 && Arpg::Loot::TakePlan(item->GetEntry(), rp, plan))
        {
            Arpg::Loot::ApplyRoll(player, item, plan, why);
            return;
        }
        Arpg::Loot::RollForItem(player, item, source, why, sourceId);
    }

    // Last kill script (registered after BossPity, Champions, Superuniques): plans every item of the corpse with the kill's
    // full context (Champion +1 tier, owed Unique, Champion/Superunique floor items already added).
    // m39: the Champion mode of the corpse being planned at the kill (the looter's loot GUID is not the corpse yet).
    thread_local int t_planChampionMode = -1;

    class ArpgLootPlanPlayerScript : public PlayerScript
    {
    public:
        ArpgLootPlanPlayerScript() : PlayerScript("arpg_loot_plan") { }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed)
                return;
            bool const champion = Arpg::Monsters::WasChampionKill(killed);
            t_planChampionMode = champion ? Arpg::Monsters::KilledChampionMode(killed) : -1;
            Arpg::Loot::PlanLoot(killer, killed->loot, ItemPickupSourceType::CreatureLoot, killed->GetEntry(), champion);
            t_planChampionMode = -1;
            Arpg::Loot::MaybeBeamCorpse(killer, killed);   // light beam over a corpse worth looting (owner pick)
        }
    };
}

namespace Arpg::Loot
{
    void LoadAscended()
    {
        std::vector<Core::AscendedRule> rules;
        std::map<int, int> pct;
        if (QueryResult r = WorldDatabase.Query("SELECT tier, min_raid_tier, min_paragon, value_pct FROM arpg_ascended_tier ORDER BY tier"))
            do
            {
                Field* f = r->Fetch();
                rules.push_back({ int(f[0].GetUInt8()), int(f[1].GetUInt8()), int(f[2].GetUInt16()) });
                pct[int(f[0].GetUInt8())] = int(f[3].GetUInt16());
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_ascended = rules;
        g_ascendedPct = pct;
    }

    void AllowNextBotRoll(Player* bot, int tierOffset)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_botRoll[bot->GetGUID().GetCounter()] = tierOffset;
    }

    bool IsIntellectBuild(Player* player)
    {
        return player && MainStat(player) == ITEM_MOD_INTELLECT;
    }

    uint32 MaleficWeight(Player* player)
    {
        bool const caster = IsIntellectBuild(player);
        uint32 const pct = sArpgConfig.Get().m9.maleficCasterWeightPct;
        std::lock_guard<std::mutex> l(g_lock);
        for (AffixInfo const& a : g_affixes)
            if (a.effect == "spell_dmg_pct")
                return Core::CasterWeight(a.def.weight, caster, pct);
        return 0;
    }

    int MaxAffixTierAtLevel(int level)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return Core::MaxTierForLevel(g_tiers, level);
    }

    void SetTestRaidTier(Player* player, int tier)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_testRaidTier[player->GetGUID().GetCounter()] = tier;
    }

    std::string LoadAffixData()
    {
        LoadAscended();
        std::vector<AffixInfo> affixes;
        std::map<std::pair<uint32, int>, Core::TierRange> ranges;
        std::map<int, int> unlock;
        if (QueryResult r = WorldDatabase.Query("SELECT id, name, kind, effect, slot_mask, material_mask, weight, exclusive_group, main_stat, unit, item_stat FROM arpg_affix"))
            do
            {
                Field* f = r->Fetch();
                AffixInfo a;
                a.def.id = f[0].GetUInt32();
                a.name = f[1].GetString();
                a.def.kind = f[2].GetString() == "suffix" ? Core::AffixKind::Suffix : Core::AffixKind::Prefix;
                a.effect = f[3].GetString();
                a.def.slotMask = f[4].GetUInt32();
                a.materialMask = f[5].GetUInt8();
                a.def.weight = f[6].GetUInt32();
                a.def.exclusiveGroup = f[7].GetUInt32();
                a.def.mainStat = f[8].GetUInt8();
                a.unit = f[9].GetString();
                a.itemStat = f[10].GetUInt8();
                affixes.push_back(a);
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT affix_id, tier, unlock_level, min_value, max_value FROM arpg_affix_tier"))
            do
            {
                Field* f = r->Fetch();
                int tier = int(f[1].GetUInt8());
                ranges[{ f[0].GetUInt32(), tier }] = { f[3].GetFloat(), f[4].GetFloat() };
                // T6-T8 rows (m24: proc affixes' own Ascended windows) are ranges only: Ascended tiers open through
                // arpg_ascended_tier (raid tier + Paragon), never by level.
                if (tier <= 5)
                    unlock[tier] = int(f[2].GetUInt8());
            } while (r->NextRow());
        std::vector<Core::TierRule> tiers;
        for (auto const& kv : unlock)
            tiers.push_back({ kv.first, kv.second });

        std::lock_guard<std::mutex> l(g_lock);
        g_affixes = std::move(affixes);
        g_ranges = std::move(ranges);
        g_tiers = std::move(tiers);
        std::string msg = "affixes=" + std::to_string(g_affixes.size()) + " tiers=" + std::to_string(g_tiers.size());
        TC_LOG_INFO("server.loading", "mod_arpg: loot data %s", msg.c_str());
        return msg;
    }

    void CleanOrphanAffixes()
    {
        CharacterDatabase.DirectExecute("DELETE a FROM item_instance_arpg_affix a LEFT JOIN item_instance i ON i.guid = a.item_guid WHERE i.guid IS NULL");
    }

    void LoadStatCache()
    {
        std::map<uint32, uint32> statOf;
        std::map<uint32, int> effectOf;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (AffixInfo const& a : g_affixes)
            {
                if (a.unit == "B")
                {
                    if (uint32 stat = EffectStat(a.effect))
                        statOf[a.def.id] = stat;
                }
                else if (Core::Effect e = Core::EffectFromName(a.effect); e != Core::Effect::None)
                    effectOf[a.def.id] = int(e);
            }
        }
        std::unordered_map<uint32, std::vector<StatLine>> cache;
        std::unordered_map<uint32, std::vector<EffectLine>> effects;
        size_t lines = 0, migrated = 0;
        std::map<std::pair<uint32, int>, Core::TierRange> ranges;
        {
            std::lock_guard<std::mutex> l(g_lock);
            ranges = g_ranges;
        }
        Core::ProcRankTable const pr = ProcRanks();
        Arpg::Settings const& cfg = sArpgConfig.Get();
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, affix_id, value, enchant_id, value2, tier, position FROM item_instance_arpg_affix ORDER BY item_guid, position"))
            do
            {
                Field* f = r->Fetch();
                auto fx = effectOf.find(f[1].GetUInt32());
                if (fx != effectOf.end())
                {
                    int32 value = f[2].GetInt32(), damage = f[4].GetInt32();
                    // m24 migration (owner 2026-12-10: existing items move to the new proc scale): a proc line whose chance is
                    // outside its tier's window, or that has no damage roll yet, rolls both again and gets its display row.
                    Core::Effect const e = Core::Effect(fx->second);
                    Core::ProcKind const kind = Core::ProcKindOf(e);
                    if (kind != Core::ProcKind::None)
                    {
                        int const tier = int(f[5].GetUInt8());
                        auto rg = ranges.find({ f[1].GetUInt32(), tier });
                        bool const needDamage = damage <= 0;   // crushing blow too (owner 2026-12-11: scales with it)
                        bool const outside = rg != ranges.end() && rg->second.max > 0.0f &&
                            (value < int32(rg->second.min) || value > int32(rg->second.max));
                        if (outside || needDamage)
                        {
                            if (outside)
                                value = Core::RoundToTenths(Core::PercentValue(rg->second, rand_norm()));
                            if (needDamage)
                                damage = Core::RollProcDamage(pr, pr.Row(kind, Core::ProcRankForTier(tier)), rand_norm());
                            uint32 const display = cfg.displayEnabled ? Core::EffectDisplayId(cfg.displayEffectBase, int(e), value) : 0;
                            CharacterDatabase.DirectPExecute("UPDATE item_instance_arpg_affix SET value = %d, value2 = %d%s WHERE item_guid = %u AND position = %u",
                                value, damage, display ? (", display_id = " + std::to_string(display)).c_str() : "", f[0].GetUInt32(), f[6].GetUInt32());
                            ++migrated;
                        }
                    }
                    effects[f[0].GetUInt32()].push_back({ fx->second, value, damage });
                    ++lines;
                    continue;
                }
                auto it = statOf.find(f[1].GetUInt32());
                if (it == statOf.end())
                    continue;
                cache[f[0].GetUInt32()].push_back({ it->second, f[2].GetInt32(), f[3].GetUInt32() != 0 });
                ++lines;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_itemStats = std::move(cache);
        g_itemEffects = std::move(effects);
        TC_LOG_INFO("server.loading", "mod_arpg: affix stats cached for %u items (%u lines, %u proc lines moved to the m24 scale)",
            uint32(g_itemStats.size()), uint32(lines), uint32(migrated));
    }

    std::vector<StatLine> ItemStatLines(uint32 itemGuid, bool includeNative)
    {
        std::vector<StatLine> out;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_itemStats.find(itemGuid);
        if (it != g_itemStats.end())
            for (StatLine const& sl : it->second)
                if (includeNative || !sl.native)
                    out.push_back(sl);
        return out;
    }

    std::vector<EffectLine> ItemEffectLines(uint32 itemGuid)
    {
        std::vector<EffectLine> out;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_itemEffects.find(itemGuid);
            if (it != g_itemEffects.end())
                out = it->second;
        }
        for (EffectLine const& e : ExoticLines(itemGuid))   // m24: socketed exotic gems + the exotic enchant
            out.push_back(e);
        return out;
    }

    uint32 AffixSlotGroup(ItemTemplate const* proto)
    {
        return proto ? SlotGroup(proto) : 0;
    }

    bool AffixRangeFor(std::string const& effect, int tier, Core::TierRange& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        for (AffixInfo const& a : g_affixes)
        {
            if (a.effect != effect)
                continue;
            auto it = g_ranges.find({ a.def.id, tier });
            if (it != g_ranges.end() && it->second.max > 0.0f)
                out = it->second;
            else
            {
                auto t5 = g_ranges.find({ a.def.id, 5 });
                if (t5 == g_ranges.end())
                    return false;
                out = Core::AscendedRange(t5->second, 110);
            }
            return true;
        }
        return false;
    }

    uint64 AffixSellPrice(Item const* item, uint64 basePrice)
    {
        if (!item || !basePrice)
            return basePrice;   // unsellable stays unsellable
        uint32 guid = item->GetGUID().GetCounter();
        int affixes = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto s = g_itemStats.find(guid);
            if (s != g_itemStats.end())
                affixes += int(s->second.size());
            auto e = g_itemEffects.find(guid);
            if (e != g_itemEffects.end())
                affixes += int(e->second.size());
        }
        if (!affixes)
            return basePrice;
        int level = std::max<int>(1, int(item->GetTemplate()->RequiredLevel));
        return Core::SellValue(basePrice, affixes, level, sArpgConfig.Get().sellCopperPerAffixLevel);
    }

    void InstallLootPlanner()
    {
        new ArpgLootPlanPlayerScript();
    }

    void InstallPickupHook()
    {
        ArpgHooks::ItemPickup = &PickupHook;
        ArpgHooks::ItemSellPrice = &AffixSellPrice;
    }

    bool PlanRoll(Player* player, ItemTemplate const* proto, ItemPickupSourceType source, uint32 sourceId, int maxCount,
                  bool championLoot, RollPlan& plan, std::string& why)
    {
        Arpg::Settings s = sArpgConfig.Get();
        if (!s.lootEnabled) { why = "loot disabled"; return false; }
        if (!player || !proto) { why = "no player/item"; return false; }
        int botTierOffset = 0;
        bool botAllowed = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_botRoll.find(player->GetGUID().GetCounter());
            if (it != g_botRoll.end())
            {
                botAllowed = true;
                botTierOffset = it->second;
                g_botRoll.erase(it);
            }
        }
        if (!Arpg::Scaling::IsRealPlayer(player) && !s.affixBotItems && !botAllowed) { why = "bot"; return false; }
        if (!SourceRolls(source)) { why = "source does not roll"; return false; }
        if (proto->Quality < ITEM_QUALITY_UNCOMMON || proto->Quality > ITEM_QUALITY_EPIC) { why = "quality"; return false; }
        if (proto->RandomProperty || proto->RandomSuffix) { why = "has Blizzard random stats"; return false; }
        uint32 slot = SlotBits(proto);
        if (!slot) { why = "slot has no affixes"; return false; }

        std::vector<Core::AffixDef> pool;
        std::vector<Core::TierRule> tiers;
        bool const casterBuild = IsIntellectBuild(player);   // m69: Malefic drops more often for Intellect builds
        {
            std::lock_guard<std::mutex> l(g_lock);
            uint8 mat = Material(proto);
            for (AffixInfo const& a : g_affixes)
                if ((!a.materialMask || !mat || (a.materialMask & mat)) && ItemCarriesStat(proto, a.itemStat))
                {
                    pool.push_back(a.def);
                    if (a.effect == "spell_dmg_pct" || a.effect == "spell_power")   // m74: the flat one too
                        pool.back().weight = Core::CasterWeight(a.def.weight, casterBuild, s.m9.maleficCasterWeightPct);
                }
            tiers = g_tiers;
        }

        plan = RollPlan();
        plan.itemId = proto->ItemId;
        plan.source = source;
        plan.sourceId = sourceId;
        plan.championLoot = championLoot;

        Core::RollRequest req;
        req.quality = int(proto->Quality);
        req.slotBit = slot;
        int const lootLevel = LootLevelFor(player);   // player level, capped by the zone ceiling (task 4.8)
        req.playerLevel = lootLevel;
        req.playerMainStat = MainStat(player);
        req.smartLootPct = s.smartLootPct;
        req.maxCount = maxCount;
        // Boss loot (task 4.4, BALANCE §13): highest tier the loot level allows; a pending god roll forces 5 affixes on an epic.
        bool const bossLoot = source == ItemPickupSourceType::CreatureLoot && IsBossEntry(sourceId);
        // A Unique owed by this creature (boss / Superunique ladder): the first of its items whose slot has a Unique becomes it.
        if (source == ItemPickupSourceType::CreatureLoot && sourceId && PendingUnique(player, false) == sourceId)
            if ((plan.makeUnique = UniqueForBase(player, proto->InventoryType, proto->Class, proto->SubClass, proto->RequiredLevel)))
            {
                // A Superunique owes its own Unique: only an item of that Unique's slot takes it.
                if (uint32 own = PendingUniqueId(player))
                {
                    bool const fits = UniqueFitsBase(player, own, proto->InventoryType, proto->Class, proto->SubClass, proto->RequiredLevel);
                    plan.makeUnique = fits ? own : 0;
                }
            }
            if (plan.makeUnique)
            {
                req.maxCount = 4;  // 4 affixes + the power line
                PendingUnique(player, true);
                SetUniqueMisses(player, sourceId, 0);
            }
        // Champion loot (m3 task 3.3): +1 affix tier for items from a Champion's corpse.
        if (championLoot)
            req.tierBonus += 1;
        req.tierBonus += botTierOffset;   // party bot gear: below the player's tier
        // Crafting wheel (SPEC 4.8): a tradeskill recipe's colour sets the roll; orange/yellow may make a Unique.
        CraftInfo craft;
        if (source == ItemPickupSourceType::Spell && (craft = CraftFor(player, sourceId)).isCraft)
        {
            UseCatalyst(player, craft, Core::MaxTierForLevel(tiers, lootLevel));   // a catalyst in the bags is used up here
            req.tierBonus += craft.mods.tierBonus;
            req.extraCount = craft.mods.extraAffixes;
            req.tierCap = craft.mods.tierCap;
            if (uint32 u = UniqueForBase(player, proto->InventoryType, proto->Class, proto->SubClass, proto->RequiredLevel))
                if (RollCraftUnique(player, craft))
                {
                    plan.makeUnique = u;
                    req.maxCount = 4;
                }
        }
        if (bossLoot)
        {
            req.tierAtMax = true;  // the highest tier the loot level allows (not above it)
            if (proto->Quality == ITEM_QUALITY_EPIC && GodRollPending(player))
            {
                req.forceCount = 5;
                plan.godRoll = true;
            }
        }
        // Ascended tiers (BALANCE §12): in a raid, raid tier + Paragon may lift the cap above T5 (T6-T8).
        {
            int raidTier = RaidTierForRoll(player);
            if (raidTier > 0)
            {
                std::vector<Core::AscendedRule> rules;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    rules = g_ascended;
                }
                int base = Core::MaxTierForLevel(tiers, lootLevel);
                int asc = Core::MaxAffixTier(base, raidTier, Arpg::Paragon::ParagonLevel(player), rules.data(), int(rules.size()));
                if (asc > base)
                {
                    req.absoluteMaxTier = asc;
                    req.tierBonus += asc - base;
                }
            }
        }
        // Magic find (of Fortune / Lucky): chance in hundredths of a percent for +1 tier (BALANCE §13 pity is separate).
        // m35: the personal monster tier at the max level adds Arpg.Difficulty.TierMagicFindPct % per tier in the open world.
        int32 mf = EffectTotal(player, Core::Effect::MagicFindPct);
        if (player->GetMap() && !player->GetMap()->Instanceable())
            mf += int32(float(Arpg::Character::DifficultyOf(player).tier) * sArpgConfig.Get().difficultyTierMagicFindPct * 100.0f);
        // m39: the difficulty slider where the player stands (open world / the 5-man's dungeon slider), and a Champion
        // mode's own bonus on a Champion's corpse.
        mf += int32(Arpg::Character::RewardOf(player).magicFindPct * 100.0f);
        if (championLoot)
            mf += int32(Arpg::Core::ModeReward(sArpgConfig.Get().championModeRewards,
                t_planChampionMode >= 0 ? t_planChampionMode : Arpg::Monsters::LootingChampionMode(player)).magicFindPct * 100.0f);
        if (mf > 0)
            if (int32(urand(0, 9999)) < std::min<int32>(mf, 10000))
                req.tierBonus += 1;
        // Typed blank bases (m6-blank-bases): a dropped or bought blank rolls the most affixes for its quality; a crafted one
        // keeps the crafting wheel's count.
        if (!craft.isCraft && (IsBlank(proto->ItemId) || (InQuestRoll() && proto->Quality >= ITEM_QUALITY_RARE)) &&   // m73: kept rewards too
            !(InQuestRoll() && int(player->GetLevel()) < sArpgConfig.Get().m9.questFullAffixLevel))   // m18: early quest rewards
            req.forceCount = Core::BlankAffixCount(int(proto->Quality), req.maxCount);
        if (sArpgConfig.Get().forceAffixCount > 0)   // tests (e.g. 72-imbue needs a free line)
            req.forceCount = sArpgConfig.Get().forceAffixCount;
        plan.rolled = Core::RollAffixes(pool, tiers, req, [](uint32_t n) { return n ? urand(0, n - 1) : 0u; });
        if (plan.rolled.empty()) { why = "nothing rolled"; return false; }
        if (bossLoot && plan.rolled.size() >= 5)
        {
            GodRollGranted(player);   // any 5-affix boss item (forced or lucky) resets the counter
            Arpg::TestEvents::Record(player->GetGUID().GetCounter(), std::string("godroll granted") + (plan.godRoll ? " (pity)" : ""));
        }
        int nameTier = 0;
        for (Core::RolledAffix const& r : plan.rolled)
            if (r.tier > nameTier)   // the item is named after its highest-tier affix (first one on ties)
            {
                nameTier = r.tier;
                plan.nameAffixId = r.affixId;
            }
        return true;
    }

    // One rolled affix's value at `budget` (the item's B budget): the plan's fixed roll when it has one (corpse loot), else a
    // fresh one. Flat (B) affixes in stat points, pct affixes in hundredths rounded to tenths, flags 1.
    int32 RolledValue(AffixInfo const& a, Core::RolledAffix const& r, uint32 budget,
                      std::map<std::pair<uint32, int>, Core::TierRange>& ranges, std::map<int, int> const& ascPct)
    {
        Core::TierRange range = ranges[{ a.def.id, r.tier }];
        if (r.tier > 5 && range.max <= 0.0f)   // Ascended: T5 range x the tier's %
        {
            auto it = ascPct.find(r.tier);
            range = Core::AscendedRange(ranges[{ a.def.id, 5 }], it == ascPct.end() ? 100 : it->second);
        }
        double const t = r.roll >= 0.0 ? r.roll : rand_norm();
        if (a.unit == "B")
            return int32(Core::FlatValue(budget, range, t));
        if (a.unit == "pct")
            return Core::RoundToTenths(Core::PercentValue(range, t));   // shown to 0.1%
        return 1;
    }

    int32 PlanSuffixId(RollPlan const& plan)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        if (!s.displayEnabled || !s.displaySuffixBase)
            return 0;
        if (plan.makeUnique)
            return -int32(s.displaySuffixBase + 1000 + plan.makeUnique);
        return plan.nameAffixId ? -int32(s.displaySuffixBase + plan.nameAffixId) : 0;
    }

    // The roll's values for `lootLevel`; `player` may be null (auction listings: no owner, no events, no Unique).
    int ApplyRollAt(Player* player, Item* item, RollPlan const& plan, int lootLevel, std::string& why)
    {
        Arpg::Settings s = sArpgConfig.Get();
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto) { why = "no item"; return 0; }
        std::vector<Core::RolledAffix> const& rolled = plan.rolled;
        std::map<uint32, AffixInfo> byId;
        std::map<std::pair<uint32, int>, Core::TierRange> ranges;
        std::vector<Core::TierRule> tiers;
        std::map<int, int> ascPct;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (AffixInfo const& a : g_affixes)
                byId[a.def.id] = a;
            ranges = g_ranges;
            tiers = g_tiers;
            ascPct = g_ascendedPct;
        }
        uint32 budget = BudgetB(proto, uint8(lootLevel)).budget;
        uint32 itemGuid = item->GetGUID().GetCounter();
        std::string summary;
        std::vector<StatLine> statLines;
        std::vector<EffectLine> effectLines;
        // With our display rows the item also gets a random-suffix id (below), which makes the client show slot 8 too:
        // five lines. Without them (old behaviour) slot 8 is hidden (MoP reforge slot), so start at 9.
        uint32 nextNativeSlot = s.displayEnabled ? uint32(PROP_ENCHANTMENT_SLOT_0) : uint32(PROP_ENCHANTMENT_SLOT_1);
        CharacterDatabase.DirectPExecute("DELETE FROM item_instance_arpg_affix WHERE item_guid = %u", itemGuid);
        for (size_t i = 0; i < rolled.size() && i < 5; ++i)
        {
            if (!byId.count(rolled[i].affixId))
                continue;   // affix removed by a reload since the plan was made
            AffixInfo const& a = byId[rolled[i].affixId];
            int32 value = rolled[i].fixedValue != INT32_MIN ? rolled[i].fixedValue : RolledValue(a, rolled[i], budget, ranges, ascPct);

            uint32 enchantId = 0;    // Blizzard row that APPLIES the stat (core enchant code); 0 = AffixStats applies it
            uint32 displayId = 0;    // our client patch row that only SHOWS the line (server doesn't know it)
            uint32 const flatStat = (a.unit == "B") ? EffectStat(a.effect) : 0;
            if (flatStat && s.displayEnabled)
            {
                int ds = Core::DisplayStatFromItemMod(flatStat);
                Core::DisplayRule rule{ s.displayBase, s.displayStride };
                displayId = ds < 0 ? 0 : Core::DisplayEnchantId(rule, Core::DisplayStat(ds), value);
                if (displayId && nextNativeSlot <= PROP_ENCHANTMENT_SLOT_4)
                    item->SetEnchantment(EnchantmentSlot(nextNativeSlot++), displayId, 0, 0);
                else
                    displayId = 0;   // no row for this value, or 5 lines already: ArpgUI shows it
            }
            else if (!flatStat && s.displayEnabled && a.unit != "B")
            {
                // Effect affix line ("1.5% of damage dealt heals you"): our client patch row, display only.
                Core::Effect e = Core::EffectFromName(a.effect);
                displayId = e == Core::Effect::None ? 0 :
                    Core::EffectDisplayId(s.displayEffectBase, int(e), value, a.unit == "flag");
                if (displayId && nextNativeSlot <= PROP_ENCHANTMENT_SLOT_4)
                    item->SetEnchantment(EnchantmentSlot(nextNativeSlot++), displayId, 0, 0);
                else
                    displayId = 0;
            }
            else if (flatStat)
            {
                Core::EnchantMatch m = NativeEnchants().Nearest(flatStat, uint32(value));
                if (m.enchantId && std::abs(int32(m.amount) - value) * 20 <= value && nextNativeSlot <= PROP_ENCHANTMENT_SLOT_4)
                {
                    enchantId = m.enchantId;
                    value = int32(m.amount);
                    item->SetEnchantment(EnchantmentSlot(nextNativeSlot++), enchantId, 0, 0);
                }
            }
            // m24: proc lines also roll a damage % in their rank's window (tier -> rank; Ascended = rank 6).
            int32 damage = 0;
            if (Core::Effect pe = Core::EffectFromName(a.effect); Core::ProcKindOf(pe) != Core::ProcKind::None)
            {
                Core::ProcRankTable const pr = ProcRanks();
                damage = rolled[i].fixedDamage > 0 ? rolled[i].fixedDamage :
                    Core::RollProcDamage(pr, pr.Row(Core::ProcKindOf(pe), Core::ProcRankForTier(rolled[i].tier)), rand_norm());
            }
            if (a.effect == "prismatic_socket")   // Socketed: a real prismatic socket (the belt buckle's enchant)
                item->SetEnchantment(PRISMATIC_ENCHANTMENT_SLOT, 3729, 0, 0);
            if (flatStat)
                statLines.push_back({ flatStat, value, enchantId != 0 });
            else if (Core::Effect e = Core::EffectFromName(a.effect); e != Core::Effect::None)
                effectLines.push_back({ int(e), value, damage });
            CharacterDatabase.DirectPExecute("INSERT INTO item_instance_arpg_affix (item_guid, position, affix_id, tier, value, value2, enchant_id, display_id) "
                "VALUES (%u, %u, %u, %u, %d, %d, %u, %u)", itemGuid, uint32(i), a.def.id, uint32(rolled[i].tier), value, damage, enchantId, displayId);
            summary += (summary.empty() ? "" : ", ") + a.name + " T" + std::to_string(rolled[i].tier) + "=" + std::to_string(value) +
                (damage ? "/d" + std::to_string(damage) : std::string()) +
                (enchantId ? "(native)" : displayId ? "(shown)" : "");
        }
        if (s.displayEnabled && plan.nameAffixId && s.displaySuffixBase)
            item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, -int32(s.displaySuffixBase + plan.nameAffixId));   // field only
        if (plan.makeUnique && player)
        {
            std::string msg;
            int tier = std::max(1, Core::MaxTierForLevel(tiers, lootLevel));
            if (MakeUnique(player, item, plan.makeUnique, tier, msg))
                summary += " | " + msg;
        }
        if (player && item->IsInWorld())   // in the bags; a mailed item (overflow) is saved by the mail
            item->SetState(ITEM_CHANGED, player);
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (player)
                g_lastItem[player->GetGUID().GetCounter()] = itemGuid;
            g_itemStats[itemGuid] = statLines;   // new items are in bags, never equipped yet: no stats to re-apply
            g_itemEffects[itemGuid] = effectLines;
        }
        if (player)
            Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "affix item=" + std::to_string(proto->ItemId) + " guid=" +
                std::to_string(itemGuid) + " q=" + std::to_string(proto->Quality) + " n=" + std::to_string(rolled.size()) +
                (plan.championLoot ? " champion" : "") + (plan.planned ? " planned" : "") + " " + summary);
        else
            why = summary;
        return int(rolled.size());
    }

    std::vector<StoredAffix> StoredAffixes(uint32 itemGuid)
    {
        std::vector<StoredAffix> out;
        std::map<uint32, AffixInfo> byId;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (AffixInfo const& a : g_affixes)
                byId[a.def.id] = a;
        }
        if (QueryResult r = CharacterDatabase.PQuery("SELECT position, affix_id, tier, value, value2 FROM item_instance_arpg_affix "
            "WHERE item_guid = %u ORDER BY position", itemGuid))
            do
            {
                Field* f = r->Fetch();
                StoredAffix s;
                s.position = f[0].GetUInt32();
                s.affixId = f[1].GetUInt32();
                s.tier = int(f[2].GetUInt32());
                s.value = f[3].GetInt32();
                s.value2 = f[4].GetInt32();
                auto it = byId.find(s.affixId);
                if (it != byId.end())
                {
                    s.name = it->second.name;
                    s.unit = it->second.unit;
                    s.prefix = it->second.def.kind == Core::AffixKind::Prefix;
                    s.exclusiveGroup = it->second.def.exclusiveGroup;
                }
                out.push_back(s);
            } while (r->NextRow());
        return out;
    }

    std::vector<StoredAffix> AllowedAffixes(Item const* item)
    {
        std::vector<StoredAffix> out;
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        uint32 const slot = proto ? SlotBits(proto) : 0;
        if (!slot)
            return out;
        std::lock_guard<std::mutex> l(g_lock);
        uint8 const mat = Material(proto);
        for (AffixInfo const& a : g_affixes)
            if ((a.def.slotMask & slot) && a.def.weight && (!a.materialMask || !mat || (a.materialMask & mat)) &&
                ItemCarriesStat(proto, a.itemStat))
            {
                StoredAffix s;
                s.affixId = a.def.id;
                s.name = a.name;
                s.unit = a.unit;
                s.prefix = a.def.kind == Core::AffixKind::Prefix;
                s.exclusiveGroup = a.def.exclusiveGroup;
                out.push_back(s);
            }
        return out;
    }

    int RewriteAffixes(Player* player, Item* item, std::vector<Core::RolledAffix> const& lines, std::string& why)
    {
        if (!player || !item || lines.empty())
        {
            why = "nothing to write";
            return 0;
        }
        Arpg::Settings const& s = sArpgConfig.Get();
        RollPlan plan;
        plan.itemId = item->GetEntry();
        plan.rolled = lines;
        int32 const rp = item->GetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID);
        if (rp < 0 && s.displaySuffixBase && uint32(-rp) > s.displaySuffixBase)
            plan.nameAffixId = uint32(-rp) - s.displaySuffixBase;   // keep the item's name
        for (uint8 slot = PROP_ENCHANTMENT_SLOT_0; slot <= PROP_ENCHANTMENT_SLOT_4; ++slot)
            item->ClearEnchantment(EnchantmentSlot(slot));
        item->ClearEnchantment(PRISMATIC_ENCHANTMENT_SLOT);
        int const n = ApplyRollAt(player, item, plan, LootLevelFor(player), why);
        item->SetState(ITEM_CHANGED, player);
        return n;
    }

    int ApplyRoll(Player* player, Item* item, RollPlan const& plan, std::string& why)
    {
        if (!player) { why = "no player"; return 0; }
        return ApplyRollAt(player, item, plan, LootLevelFor(player), why);
    }

    int RollForAuction(Item* item, int level, int tierOffset, std::string& why)
    {
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto) { why = "no item"; return 0; }
        if (proto->Quality < ITEM_QUALITY_UNCOMMON || proto->Quality > ITEM_QUALITY_EPIC) { why = "quality"; return 0; }
        if (proto->RandomProperty || proto->RandomSuffix) { why = "has Blizzard random stats"; return 0; }
        uint32 slot = SlotBits(proto);
        if (!slot) { why = "slot has no affixes"; return 0; }
        std::vector<Core::AffixDef> pool;
        std::vector<Core::TierRule> tiers;
        {
            std::lock_guard<std::mutex> l(g_lock);
            uint8 mat = Material(proto);
            for (AffixInfo const& a : g_affixes)
                if ((!a.materialMask || !mat || (a.materialMask & mat)) && ItemCarriesStat(proto, a.itemStat))
                    pool.push_back(a.def);
            tiers = g_tiers;
        }
        RollPlan plan;
        plan.itemId = proto->ItemId;
        Core::RollRequest req;
        req.quality = int(proto->Quality);
        req.slotBit = slot;
        req.playerLevel = std::max(1, level);
        req.smartLootPct = 0;           // no buyer to favour
        req.tierBonus = tierOffset;
        plan.rolled = Core::RollAffixes(pool, tiers, req, [](uint32_t n) { return n ? urand(0, n - 1) : 0u; });
        if (plan.rolled.empty()) { why = "nothing rolled"; return 0; }
        int nameTier = 0;
        for (Core::RolledAffix const& a : plan.rolled)
            if (a.tier > nameTier)
            {
                nameTier = a.tier;
                plan.nameAffixId = a.affixId;
            }
        return ApplyRollAt(nullptr, item, plan, req.playerLevel, why);
    }

    int RollForItem(Player* player, Item* item, ItemPickupSourceType source, std::string& why, uint32 sourceId, int maxCount)
    {
        RollPlan plan;
        bool const championLoot = source == ItemPickupSourceType::CreatureLoot && Arpg::Monsters::IsLootingChampion(player);
        if (!item || !PlanRoll(player, item->GetTemplate(), source, sourceId, maxCount, championLoot, plan, why))
            return 0;
        return ApplyRoll(player, item, plan, why);
    }

    void PlanLoot(Player* owner, ::Loot& loot, ItemPickupSourceType source, uint32 sourceId, bool championLoot)
    {
        if (!owner)
            return;
        // m6-blank-bases (a): a share of the gear (floor items included) comes as its blank, before anything is planned.
        MaybeBlankLoot(owner, loot);
        uint32 now = getMSTime();
        for (LootItem& li : loot.items)
        {
            if (li.currency || li.is_looted || li.randomPropertyId)
                continue;
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(li.itemid);
            RollPlan plan;
            std::string why;
            if (!proto || !PlanRoll(owner, proto, source, sourceId, 0, championLoot, plan, why))
            {
                if (proto)
                    ApplyFilter(owner, loot, li, 0, 0, false);   // greys / whites go through the filter too
                continue;
            }
            int bestTier = 0;
            for (Core::RolledAffix const& r : plan.rolled)
                bestTier = std::max(bestTier, r.tier);
            if (!ApplyFilter(owner, loot, li, int(plan.rolled.size()), bestTier, plan.makeUnique != 0))
            {
                if (plan.makeUnique)
                    SetPendingUnique(owner, sourceId, plan.makeUnique);   // never happens (Uniques are protected); safety
                continue;   // sold or left: the plan is dropped
            }
            int32 rp = PlanSuffixId(plan);
            if (!rp)
                continue;   // no display rows: nothing to show in the loot window - roll at pickup as before
            plan.planned = true;
            for (Core::RolledAffix& r : plan.rolled)
                r.roll = rand_norm();   // values fixed now: the loot window preview shows what the pickup gives
            li.randomPropertyId = rp;   // the loot window shows the final name ("X of the Whale", "X - <Unique>")
            // The suffix factor too, as the core gives an item with a suffix (Item::UpdateItemSuffixFactor): with 0 the client
            // shows the plain name in the loot window (owner 2026-11-27: the name only appeared in the bags).
            li.randomSuffix = GenerateEnchSuffixFactor(li.itemid);
            {
                std::lock_guard<std::mutex> l(g_lock);
                // Drop plans nobody picked up for an hour (corpses despawn long before), and cap the store.
                for (auto it = g_plans.begin(); it != g_plans.end();)
                {
                    auto& dq = it->second;
                    while (!dq.empty() && getMSTimeDiff(dq.front().madeAt, now) > 3600000)
                        dq.pop_front();
                    it = dq.empty() ? g_plans.erase(it) : std::next(it);
                }
                plan.madeAt = now;
                g_plans[{ li.itemid, rp }].push_back(plan);
            }
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "loot plan item=" + std::to_string(li.itemid) + " rp=" +
                std::to_string(rp) + " n=" + std::to_string(plan.rolled.size()) + " unique=" + std::to_string(plan.makeUnique) +
                (championLoot ? " champion" : ""));
        }
    }

    std::vector<StatLine> PlannedStatLines(uint32 itemId, int32 rp, int level)
    {
        std::vector<StatLine> out;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto || !rp)
            return out;
        RollPlan plan;
        std::map<uint32, AffixInfo> byId;
        std::map<std::pair<uint32, int>, Core::TierRange> ranges;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_plans.find({ itemId, rp });
            if (it == g_plans.end() || it->second.empty())
                return out;
            plan = it->second.front();
            for (AffixInfo const& a : g_affixes)
                byId[a.def.id] = a;
            ranges = g_ranges;
        }
        uint32 budget = BudgetB(proto, uint8(std::max(1, level))).budget;
        for (Core::RolledAffix const& r : plan.rolled)
        {
            auto a = byId.find(r.affixId);
            if (a == byId.end() || a->second.unit != "B")
                continue;
            uint32 stat = EffectStat(a->second.effect);
            if (!stat)
                continue;
            Core::TierRange range = ranges[{ r.affixId, std::min(r.tier, 5) }];
            out.push_back({ stat, int32(Core::FlatValue(budget, range, 0.5)), false });
        }
        return out;
    }

    uint32 SpecMainStat(Player* player)
    {
        return player ? MainStat(player) : 0;
    }

    std::string PlanPreview(Player* player, uint32 itemId, int32 rp)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!player || !proto || rp >= 0)
            return "";
        RollPlan plan;
        std::map<uint32, AffixInfo> byId;
        std::map<std::pair<uint32, int>, Core::TierRange> ranges;
        std::map<int, int> ascPct;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_plans.find({ itemId, rp });
            if (it == g_plans.end() || it->second.empty())
                return "";
            plan = it->second.front();   // the one TakePlan hands out next
            for (AffixInfo const& a : g_affixes)
                byId[a.def.id] = a;
            ranges = g_ranges;
            ascPct = g_ascendedPct;
        }
        uint32 budget = BudgetB(proto, uint8(LootLevelFor(player))).budget;
        std::string out;
        for (size_t i = 0; i < plan.rolled.size() && i < 5; ++i)
        {
            auto a = byId.find(plan.rolled[i].affixId);
            if (a == byId.end())
                continue;
            int32 value = RolledValue(a->second, plan.rolled[i], budget, ranges, ascPct);
            std::string part;
            if (uint32 stat = a->second.unit == "B" ? EffectStat(a->second.effect) : 0)
            {
                int ds = Core::DisplayStatFromItemMod(stat);
                if (ds >= 0)
                    part = "s:" + std::to_string(ds) + ":" + std::to_string(value);
            }
            else if (Core::Effect e = Core::EffectFromName(a->second.effect); e != Core::Effect::None)
                part = "e:" + std::to_string(int(e)) + ":" + std::to_string(a->second.unit == "pct" ? (value + 5) / 10 : 0);
            if (!part.empty())
                out += (out.empty() ? "" : ";") + part;
        }
        if (plan.makeUnique)
            out += std::string(out.empty() ? "" : ";") + "u:" + std::to_string(plan.makeUnique) + ":0";
        return out;
    }

    // "s:<display stat>:<value>" for a flat stat line, "e:<effect>:<tenths, 0 = flag>" for an effect, "" = no text.
    static std::string LineCode(AffixInfo const& a, int32 value)
    {
        if (uint32 stat = a.unit == "B" ? EffectStat(a.effect) : 0)
        {
            int ds = Core::DisplayStatFromItemMod(stat);
            return ds >= 0 ? "s:" + std::to_string(ds) + ":" + std::to_string(value) : "";
        }
        if (Core::Effect e = Core::EffectFromName(a.effect); e != Core::Effect::None)
            return "e:" + std::to_string(int(e)) + ":" + std::to_string(a.unit == "pct" ? (value + 5) / 10 : 0);
        return "";
    }

    std::string AffixLineCode(uint32 affixId, int32 value)
    {
        AffixInfo a;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = std::find_if(g_affixes.begin(), g_affixes.end(), [affixId](AffixInfo const& x) { return x.def.id == affixId; });
            if (it == g_affixes.end())
                return "";
            a = *it;
        }
        return LineCode(a, value);
    }

    std::string StoredItemPreview(uint32 itemGuid)
    {
        std::map<uint32, AffixInfo> byId;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (AffixInfo const& a : g_affixes)
                byId[a.def.id] = a;
        }
        std::string out;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT affix_id, value FROM item_instance_arpg_affix WHERE item_guid = %u "
            "ORDER BY position", itemGuid))
            do
            {
                Field* f = r->Fetch();
                auto a = byId.find(f[0].GetUInt32());
                if (a == byId.end())
                    continue;
                std::string const part = LineCode(a->second, f[1].GetInt32());
                if (!part.empty())
                    out += (out.empty() ? "" : ";") + part;
            } while (r->NextRow());
        if (QueryResult r = CharacterDatabase.PQuery("SELECT unique_id FROM item_instance_arpg_unique WHERE item_guid = %u", itemGuid))
            out += std::string(out.empty() ? "" : ";") + "u:" + std::to_string(r->Fetch()[0].GetUInt32()) + ":0";
        return out;
    }

    std::string LastItemPreview(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto last = g_lastItem.find(player->GetGUID().GetCounter());
        if (last == g_lastItem.end())
            return "";
        uint32 guid = uint32(last->second);
        std::vector<std::string> parts;
        if (auto it = g_itemStats.find(guid); it != g_itemStats.end())
            for (StatLine const& s : it->second)
                if (int ds = Core::DisplayStatFromItemMod(s.stat); ds >= 0)
                    parts.push_back("s:" + std::to_string(ds) + ":" + std::to_string(s.value));
        if (auto it = g_itemEffects.find(guid); it != g_itemEffects.end())
            for (EffectLine const& e : it->second)
                parts.push_back("e:" + std::to_string(e.effect) + ":" + std::to_string((e.value + 5) / 10));
        std::string out;
        for (std::string const& p : parts)
            out += (out.empty() ? "" : ";") + p;
        return out;
    }

    bool TakePlan(uint32 itemId, int32 rp, RollPlan& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_plans.find({ itemId, rp });
        if (it == g_plans.end() || it->second.empty())
            return false;
        out = it->second.front();
        it->second.pop_front();
        if (it->second.empty())
            g_plans.erase(it);
        return true;
    }

    uint32 LastItemGuid(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_lastItem.find(player->GetGUID().GetCounter());
        return it == g_lastItem.end() ? 0 : uint32(it->second);
    }

    std::string DescribeLastItem(Player* player)
    {
        uint64 itemGuid = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_lastItem.find(player->GetGUID().GetCounter());
            if (it == g_lastItem.end())
                return "no item rolled for this character since the server started";
            itemGuid = it->second;
        }
        std::map<uint32, std::string> names;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (AffixInfo const& a : g_affixes)
                names[a.def.id] = a.name;
        }
        QueryResult r = CharacterDatabase.PQuery("SELECT affix_id, tier, value, enchant_id, display_id FROM item_instance_arpg_affix WHERE item_guid = %u ORDER BY position", uint32(itemGuid));
        std::string out = "item guid=" + std::to_string(itemGuid);
        if (Item* it = player->GetItemByGuid(ObjectGuid(HighGuid::Item, uint32(itemGuid))))
            if (int32 rp = it->GetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID); rp < 0)
                if (ItemRandomSuffixEntry const* sfx = sItemRandomSuffixStore.LookupEntry(uint32(-rp)))
                    out += std::string(" name=\"") + sfx->nameSuffix + "\"";
        if (Item* it = player->GetItemByGuid(ObjectGuid(HighGuid::Item, uint32(itemGuid))))
            out += " sell=" + std::to_string(AffixSellPrice(it, uint64(it->GetTemplate()->SellPrice) * it->GetCount()));
        if (UniqueOf(uint32(itemGuid)).uniqueId)
            out += " " + DescribeUnique(UniqueOf(uint32(itemGuid)));
        int n = 0;
        if (r)
            do
            {
                Field* f = r->Fetch();
                out += " | " + names[f[0].GetUInt32()] + " T" + std::to_string(f[1].GetUInt8()) + "=" + std::to_string(f[2].GetInt32()) +
                    (f[3].GetUInt32() ? " native" : f[4].GetUInt32() ? " shown=" + std::to_string(f[4].GetUInt32()) : "");
                ++n;
            } while (r->NextRow());
        return "affixes=" + std::to_string(n) + " " + out;
    }
}
