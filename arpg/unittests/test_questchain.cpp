// Quest chain reward rules (change m14-quest-chain-rewards).
#include "TestHarness.h"
#include "QuestChain.h"

#include <set>

using namespace Arpg::Core;

TEST(questchain_level_capped_at_zone_max)
{
    CHECK_EQ(QuestChainRewardLevel(60, 20), 20);   // an old zone at 60: its own level
    CHECK_EQ(QuestChainRewardLevel(15, 20), 15);   // still inside the zone's range: the player's level
    CHECK_EQ(QuestChainRewardLevel(90, 0), 90);    // unknown zone: no cap
    CHECK_EQ(QuestChainRewardLevel(0, 10), 1);
}

TEST(questchain_slot_order_covers_every_slot_once)
{
    auto a = ChainSlotOrder(0, false);
    CHECK_EQ(int(a.size()), 12);
    CHECK(a.front() == ChainSlot::Head);
    std::set<ChainSlot> s(a.begin(), a.end());
    CHECK_EQ(int(s.size()), 12);
    CHECK(!s.count(ChainSlot::OffHand));            // no off hand worn -> never an off-hand reward

    auto b = ChainSlotOrder(12, true);
    CHECK_EQ(int(b.size()), 13);
    CHECK(b.front() == ChainSlot::OffHand);
    CHECK(b[1] == ChainSlot::Head);                 // wraps around
    CHECK(ChainSlotOrder(25, false).front() == ChainSlot::Neck);
}
