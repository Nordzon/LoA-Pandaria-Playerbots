// Next-tier gather bonus (change m10b-gather-next-tier).
#include "TestHarness.h"
#include "Gathering.h"

using namespace Arpg::Core;

TEST(gather_next_tier_from_its_level_only)
{
    CHECK_EQ(NextTierCount(19, 20, 1, 4, 3), 0);   // copper -> tin from level 20
    CHECK_EQ(NextTierCount(25, 20, 1, 4, 0), 1);
    CHECK_EQ(NextTierCount(25, 20, 1, 4, 3), 4);
    CHECK_EQ(NextTierCount(25, 20, 1, 4, 4), 1);   // wraps: always 1..4
    CHECK_EQ(NextTierCount(90, 20, 1, 0, 3), 0);   // max 0 = off
    CHECK_EQ(NextTierCount(30, 20, 3, 3, 7), 3);
}
