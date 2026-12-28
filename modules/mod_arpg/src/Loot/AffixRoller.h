// Rolls affixes onto a new item for a real player (m2 task 4.1c, design.md). Pool from arpg_affix / arpg_affix_tier.
#ifndef ARPG_LOOT_AFFIXROLLER_H
#define ARPG_LOOT_AFFIXROLLER_H

#include "Define.h"

#include <string>
#include <vector>
#include "Core/AffixRoll.h"
#include "Core/AffixValue.h"

class Item;
class Player;
struct ItemTemplate;
struct Loot;
enum class ItemPickupSourceType : uint8;

namespace Arpg::Core { struct RolledAffix; }

namespace Arpg::Loot
{
    // One flat stat affix on an item: core stat id (ITEM_MOD_*), value, and whether a native enchant slot shows it
    // (native lines are applied by the core's own enchantment code, the others by AffixStats).
    struct StatLine
    {
        uint32 stat = 0;
        int32 value = 0;
        bool native = false;
    };

    // (Re)loads arpg_affix + arpg_affix_tier (startup, .arpg reload). Returns a one-line summary.
    std::string LoadAffixData();
    // Startup: removes affix rows of items that no longer exist.
    void CleanOrphanAffixes();
    // Party bot gear (m7): the bot's next roll passes the "bots don't roll" gate, with this tier offset (e.g. -1).
    void AllowNextBotRoll(Player* bot, int tierOffset);
    // The highest affix tier (T1-T5) that unlocks at this level (arpg_affix_tier).
    int MaxAffixTierAtLevel(int level);
    // m69: the spec's main stat is Intellect (class default before a spec).
    bool IsIntellectBuild(Player* player);
    // m69: Malefic's roll weight for this character (Arpg.Loot.MaleficCasterWeightPct for Intellect builds).
    uint32 MaleficWeight(Player* player);
    // Tests: the character's next roll counts as a drop in a raid of this tier (Ascended tiers).
    void SetTestRaidTier(Player* player, int tier);

    // Sets ArpgHooks::ItemPickup and ArpgHooks::ItemSellPrice.
    void InstallPickupHook();

    // Vendor price of an item with affixes: template price + affixes x required level x Arpg.Loot.SellCopperPerAffixLevel.
    uint64 AffixSellPrice(Item const* item, uint64 basePrice);

    // Rolls and saves affixes for this item if the rules allow it (real player, quality, source, no Blizzard random stats).
    // Returns the number of affixes rolled (0 = skipped). `why` explains a skip.
    // sourceId: creature entry for creature loot (boss loot rules), 0 otherwise.
    // maxCount: at most this many affixes (Uniques: 4 + the power line), 0 = the quality's normal count.
    int RollForItem(Player* player, Item* item, ItemPickupSourceType source, std::string& why, uint32 sourceId = 0, int maxCount = 0);

    // Roll at loot time (owner 2026-11-22): the affixes (and Unique) are decided when a corpse/chest is filled, the loot item
    // carries the final name (suffix id), and picking it up applies exactly that plan. Values roll at pickup (not visible before).
    struct RollPlan
    {
        uint32 itemId = 0;
        std::vector<Core::RolledAffix> rolled;
        uint32 makeUnique = 0;
        uint32 nameAffixId = 0;
        bool godRoll = false;
        bool championLoot = false;
        bool planned = false;
        ItemPickupSourceType source{};
        uint32 sourceId = 0;
        uint32 madeAt = 0;
    };
    bool PlanRoll(Player* player, ItemTemplate const* proto, ItemPickupSourceType source, uint32 sourceId, int maxCount,
                  bool championLoot, RollPlan& plan, std::string& why);
    int ApplyRoll(Player* player, Item* item, RollPlan const& plan, std::string& why);
    // Living auction house (m7): rolls affixes on an ownerless item for `level` (+ tierOffset tiers). `why` = summary or reason.
    int RollForAuction(Item* item, int level, int tierOffset, std::string& why);
    // Plans every rollable item of a loot (corpse, chest) and sets each item's suffix id so the loot window shows its name.
    void PlanLoot(Player* owner, ::Loot& loot, ItemPickupSourceType source, uint32 sourceId, bool championLoot);
    bool TakePlan(uint32 itemId, int32 rp, RollPlan& out);
    // What a pickup does: the item's loot plan (by its suffix id) if there is one, else a fresh roll for this source.
    void ApplyPickupRoll(Player* player, Item* item, ItemPickupSourceType source, uint32 sourceId);

    // m18 (owner 2026-12-04): while one of these lives on this thread, a blank rolled for this player is a quest reward
    // (quest blank / chain reward): below Arpg.Quest.FullAffixLevel it rolls a normal affix count instead of the most.
    struct QuestRollScope
    {
        QuestRollScope();
        ~QuestRollScope();
    };
    bool InQuestRoll();
    // The affix lines a planned loot item will get when `player` picks it up (exact values: the plan fixes its rolls), for the
    // loot window: "s:<display stat>:<value>;e:<effect>:<tenths, 0 = flag>;u:<unique id>:0". Empty = no plan. Nothing is taken.
    std::string PlanPreview(Player* player, uint32 itemId, int32 rp);
    // The same encoded lines for an item that already exists, from its saved rows (auction house items, 2026-11-28:
    // the auction list packet carries no affix enchant slots, so ArpgUI adds the lines to the tooltip).
    std::string StoredItemPreview(uint32 itemGuid);
    // One affix line in that encoding ("s:<display stat>:<value>" or "e:<effect>:<tenths>"), empty when it has no text
    // (Imbue window, 2026-12-10: spell out what each line does).
    std::string AffixLineCode(uint32 affixId, int32 value);
    // ITEM_MOD id of the player's spec main stat (class fallback below level 10).
    uint32 SpecMainStat(Player* player);
    // The same encoding (stats first, then effects; no "u:") for the last item rolled for `player` (tests).
    std::string LastItemPreview(Player* player);
    // The stat lines a planned loot item (still on a corpse) will roughly have at `level`: each flat-stat affix of the first
    // plan for (itemId, suffix id) at the middle of its tier range. Nothing is taken; empty = no plan (bots, Need rolls).
    std::vector<StatLine> PlannedStatLines(uint32 itemId, int32 rp, int level);
    // The final kill script that plans corpse loot; must be installed after BossPity, Champions and Superuniques.
    void InstallLootPlanner();

    // One effect affix on an item (leech, procs, move speed...): Core::Effect id and value in hundredths of a percent.
    struct EffectLine
    {
        int effect = 0;
        int32 value = 0;
        int32 damage = 0;   // m24: proc lines' rolled damage % (hundredths of max(AP, SP)); 0 = none / not a proc
    };

    // Startup (after CleanOrphanAffixes): loads every item's flat stat affixes into memory, so equipping never hits the DB.
    void LoadStatCache();
    // The item's flat stat affixes (empty = none). Thread-safe.
    std::vector<StatLine> ItemStatLines(uint32 itemGuid, bool includeNative);
    // The item's effect affixes plus its exotic gems / enchant (m24; empty = none). Thread-safe.
    std::vector<EffectLine> ItemEffectLines(uint32 itemGuid);
    // m24: the affix slot group bit of an item template (0 = no affixes), and the value range of the first affix with that
    // effect at a tier (T6+ = T5 x 110% unless the tier has its own row). False if no affix has the effect.
    uint32 AffixSlotGroup(ItemTemplate const* proto);
    bool AffixRangeFor(std::string const& effect, int tier, Core::TierRange& out);

    // ".arpg loot last <char>": the last item rolled for that character, read back from the database.
    std::string DescribeLastItem(Player* player);
    // Tests: low guid of the last item rolled for this character (0 = none since the server started).
    uint32 LastItemGuid(Player* player);

    // --- Imbue support (change m11-crafting, see openspec/changes/m11-crafting/design.md) ---
    struct StoredAffix
    {
        uint32 position = 0;
        uint32 affixId = 0;
        int tier = 0;
        int32 value = 0;
        int32 value2 = 0;        // m24: proc damage % (hundredths), 0 = none
        std::string name;
        std::string unit;        // "B" flat, "pct" hundredths of a percent, "flag"
        bool prefix = true;
        uint32 exclusiveGroup = 0;
    };
    // The item's saved affix lines in order (empty = none).
    std::vector<StoredAffix> StoredAffixes(uint32 itemGuid);
    // Affixes the item's slot / material / stats allow (value fields unset).
    std::vector<StoredAffix> AllowedAffixes(Item const* item);
    // Rewrites the item's affixes: a line with fixedValue keeps it, the others roll at the player's loot level. Clears the
    // old enchant slots first and keeps the item's name affix. Returns the number of lines (0 = failed, why says why).
    int RewriteAffixes(Player* player, Item* item, std::vector<Core::RolledAffix> const& lines, std::string& why);
}

#endif
