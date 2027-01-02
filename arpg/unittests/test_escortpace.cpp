#include "TestHarness.h"

#include "EscortPace.h"

using namespace Arpg::Core;

TEST(escortpace_matches_the_player_up_to_the_top_speed)
{
    EscortPaceRules r;
    CHECK(EscortSpeed(7.0f, 5.0f, false, false, r) == 7.0f);
    CHECK(EscortSpeed(8.4f, 5.0f, false, false, r) == 8.4f);
    CHECK(EscortSpeed(14.0f, 5.0f, false, false, r) == 10.0f);
    CHECK(EscortSpeed(3.5f, 5.0f, false, false, r) == 7.0f);      // a slowed player does not slow the NPC, falling behind does
    r.maxSpeed = 3.0f;
    CHECK(EscortSpeed(9.0f, 5.0f, false, false, r) == 7.0f);
}

TEST(escortpace_waits_for_a_player_behind)
{
    EscortPaceRules r;
    CHECK(EscortSpeed(7.0f, 25.0f, false, false, r) == 7.0f);
    CHECK(EscortSpeed(7.0f, 30.0f, false, false, r) == EscortWalkSpeed);
    CHECK(EscortSpeed(7.0f, 40.0f, false, false, r) == EscortWaitSpeed);
    CHECK(EscortSpeed(7.0f, 40.0f, true, false, r) == 7.0f);      // he runs ahead
    CHECK(EscortSpeed(7.0f, 20.0f, false, true, r) == EscortWaitSpeed);   // he fights back there
}

TEST(escortpace_skips_tiny_changes)
{
    CHECK(!EscortSpeedDiffers(7.0f, 7.1f));
    CHECK(EscortSpeedDiffers(7.0f, 7.7f));
    CHECK(EscortSpeedDiffers(7.0f, 2.5f));
}
