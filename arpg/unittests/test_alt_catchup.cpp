// Alt catch-up (change m27-alt-catchup).
#include "TestHarness.h"
#include "AltCatchUp.h"

using namespace Arpg::Core;

TEST(alt_levels_in_steps_up_to_the_account_max)
{
    std::vector<int> const v = AltLevelOptions(1, 47, 5, 90);
    CHECK(v.size() == 10);           // 5..45 (9) + 47
    CHECK(v.front() == 5);
    CHECK(v[8] == 45);
    CHECK(v.back() == 47);
}

TEST(alt_levels_start_above_the_current_level)
{
    std::vector<int> const v = AltLevelOptions(20, 35, 5, 90);
    CHECK(v.size() == 3 && v[0] == 25 && v[1] == 30 && v[2] == 35);   // 35 is a step: not listed twice
    CHECK(AltLevelOptions(22, 35, 5, 90).front() == 25);
}

TEST(alt_levels_none_when_nothing_is_higher_and_capped)
{
    CHECK(AltLevelOptions(20, 20, 5, 90).empty());
    CHECK(AltLevelOptions(30, 12, 5, 90).empty());
    std::vector<int> const v = AltLevelOptions(80, 100, 5, 90);   // capped at the server's max level
    CHECK(v.size() == 2 && v.back() == 90);
    CHECK(AltLevelOptions(1, 3, 0, 90).size() == 2);              // step 0 is treated as 1
}

TEST(alt_taxi_mask_nodes)
{
    // 34 = bits 1 and 5 -> nodes 2, 6; byte 3 value 2 -> node 3*8+2 = 26; byte 15 value 128 -> node 128.
    std::vector<uint32_t> const n = TaxiMaskNodes("34 0 0 2 0 0 0 0 0 0 0 0 0 0 0 128");
    CHECK(n.size() == 4);
    CHECK(n[0] == 2 && n[1] == 6 && n[2] == 26 && n[3] == 128);
    CHECK(TaxiMaskNodes("").empty());
    CHECK(TaxiMaskNodes("0 0 0 ").empty());
}
