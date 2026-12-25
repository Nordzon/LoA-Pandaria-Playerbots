// Loot filter (change m2b task 2.1, spec loot-filter): match types, rule order, protected items, text form.
#include "TestHarness.h"
#include "LootFilter.h"

using namespace Arpg::Core;

static FilterRule Rule(std::string const& text)
{
    FilterRule r;
    CHECK(RuleFromText(text, r));
    return r;
}

TEST(filter_greys_sold_and_default_pickup)
{
    std::vector<FilterRule> rules = { Rule("quality<=0 -> sell") };
    ItemFacts grey; grey.quality = 0;
    ItemFacts green; green.quality = 2;
    int m = 0;
    CHECK(EvaluateFilter(rules, grey, m) == FilterAction::AutoSell);
    CHECK_EQ(m, 0);
    CHECK(EvaluateFilter(rules, green, m) == FilterAction::Pickup);   // no rule matches
    CHECK_EQ(m, -1);
}

TEST(filter_unusable_left_and_rule_order)
{
    std::vector<FilterRule> rules = { Rule("tier>=5 -> highlight"), Rule("usable=0 -> leave") };
    ItemFacts cloth; cloth.quality = 2; cloth.usable = false; cloth.bestTier = 2;
    ItemFacts clothT5 = cloth; clothT5.bestTier = 5;
    int m = 0;
    CHECK(EvaluateFilter(rules, cloth, m) == FilterAction::Leave);
    CHECK(EvaluateFilter(rules, clothT5, m) == FilterAction::Highlight);   // first rule wins
    CHECK_EQ(m, 0);
}

TEST(filter_protected_items_always_picked_up)
{
    std::vector<FilterRule> rules = { Rule("quality>=0 -> sell") };   // a bad rule: sell everything
    ItemFacts unique; unique.quality = 4; unique.unique = true;
    ItemFacts quest; quest.quest = true;
    int m = 0;
    CHECK(EvaluateFilter(rules, unique, m) == FilterAction::Pickup);
    CHECK_EQ(m, -1);
    CHECK(EvaluateFilter(rules, quest, m) == FilterAction::Pickup);
}

TEST(filter_match_types)
{
    ItemFacts f; f.itemId = 82437; f.quality = 4; f.itemClass = 4; f.itemSubClass = 1; f.affixCount = 3; f.bestTier = 4;
    f.itemLevel = 450; f.equippedItemLevel = 463;
    CHECK(RuleMatches(Rule("class=4 sub=1 -> leave"), f));
    CHECK(!RuleMatches(Rule("class=2 -> leave"), f));
    CHECK(RuleMatches(Rule("affixes>=3 affixes<=3 -> leave"), f));
    CHECK(!RuleMatches(Rule("affixes>=4 -> leave"), f));
    CHECK(RuleMatches(Rule("vs=0 -> sell"), f));            // lower than equipped
    CHECK(!RuleMatches(Rule("vs=1 -> pickup"), f));
    CHECK(RuleMatches(Rule("ids=1,82437 -> pickup"), f));
    CHECK(!RuleMatches(Rule("ids=1,2 -> pickup"), f));
    ItemFacts noGear = f; noGear.equippedItemLevel = -1;
    CHECK(!RuleMatches(Rule("vs=0 -> sell"), noGear));      // nothing equipped: no comparison
}

TEST(filter_text_round_trip_and_bad_input)
{
    FilterRule r = Rule("quality<=1 usable=0 class=4 tier>=3 ids=5,6 -> highlight");
    FilterRule back;
    CHECK(RuleFromText(RuleToText(r), back));
    CHECK_EQ(back.maxQuality, 1);
    CHECK_EQ(back.usable, 0);
    CHECK_EQ(back.minBestTier, 3);
    CHECK_EQ(int(back.itemIds.size()), 2);
    CHECK(back.action == FilterAction::Highlight);
    FilterRule bad;
    CHECK(!RuleFromText("quality<=1", bad));                // no action
    CHECK(!RuleFromText("colour=red -> sell", bad));        // unknown key
    CHECK(!RuleFromText("quality<=1 -> burn", bad));        // unknown action
}

TEST(filter_dismantle_only_what_gives_essences)
{
    std::vector<FilterRule> rules = { Rule("quality<=3 gear=1 -> dismantle"), Rule("quality<=1 -> sell") };
    ItemFacts green; green.quality = 2; green.gear = true; green.affixCount = 2; green.essences = 2;
    ItemFacts white; white.quality = 1; white.gear = true;            // no affixes: goes on to the next rule
    ItemFacts plainBlue; plainBlue.quality = 3; plainBlue.gear = true; // can't be dismantled, no other rule: kept
    ItemFacts unique = green; unique.unique = true;
    int m = 0;
    CHECK(EvaluateFilter(rules, green, m) == FilterAction::Dismantle);
    CHECK_EQ(m, 0);
    CHECK(EvaluateFilter(rules, white, m) == FilterAction::AutoSell);
    CHECK_EQ(m, 1);
    CHECK(EvaluateFilter(rules, plainBlue, m) == FilterAction::Pickup);
    CHECK(EvaluateFilter(rules, unique, m) == FilterAction::Pickup);   // protected
    CHECK(RuleToText(rules[0]) == "quality<=3 gear=1 -> dismantle");
}

TEST(filter_gear_only)
{
    // Owner 2026-11-28: "White: Sell" sold copper ore and rough stones - gear=1 limits a rule to weapons / armour.
    std::vector<FilterRule> rules = { Rule("quality=1 gear=1 -> sell") };
    ItemFacts whiteSword; whiteSword.quality = 1; whiteSword.gear = true;
    ItemFacts copperOre; copperOre.quality = 1; copperOre.gear = false;
    int m = 0;
    CHECK(EvaluateFilter(rules, whiteSword, m) == FilterAction::AutoSell);
    CHECK(EvaluateFilter(rules, copperOre, m) == FilterAction::Pickup);
    CHECK(RuleToText(Rule("quality=1 gear=1 -> sell")) == RuleToText(rules[0]));
    CHECK(RuleToText(rules[0]).find("gear=1") != std::string::npos);
    std::vector<FilterRule> mats = { Rule("gear=0 -> highlight") };
    CHECK(EvaluateFilter(mats, copperOre, m) == FilterAction::Highlight);
    CHECK(EvaluateFilter(mats, whiteSword, m) == FilterAction::Pickup);
}

// Presets switched off (owner 2026-11-30): an "off" rule is listed but never applied; the text form keeps the flag; the
// upgrade check is only needed while an enabled rule compares with the equipped item.
TEST(filter_disabled_rules)
{
    FilterRule off = Rule("off quality=1 gear=1 -> sell");
    CHECK(!off.enabled);
    CHECK(RuleToText(off) == "off quality>=1 quality<=1 gear=1 -> sell");
    FilterRule back;
    CHECK(RuleFromText(RuleToText(off), back));
    CHECK(!back.enabled);
    ItemFacts white; white.quality = 1; white.gear = true;
    int m = 0;
    CHECK(EvaluateFilter({ off }, white, m) == FilterAction::Pickup);   // skipped
    CHECK_EQ(m, -1);
    off.enabled = true;
    CHECK(EvaluateFilter({ off }, white, m) == FilterAction::AutoSell);
    CHECK(!NeedsEquippedLevel({ Rule("off gear=1 vs=1 -> highlight"), Rule("quality<=0 -> sell") }));
    CHECK(NeedsEquippedLevel({ Rule("gear=1 vs=1 -> highlight") }));
}
