// Shield Guard (m40-shield-guard, owner 2026-12-23).
#include "TestHarness.h"
#include "ShieldGuard.h"

using namespace Arpg::Core;

TEST(shield_guard_who)
{
    CHECK(ShieldGuardApplies(true, true, 71));      // Arms
    CHECK(ShieldGuardApplies(true, true, 65));      // Holy Paladin
    CHECK(ShieldGuardApplies(true, true, 0));       // no spec yet
    CHECK(!ShieldGuardApplies(true, false, 71));    // no shield
    CHECK(!ShieldGuardApplies(false, true, 71));    // switched off
    for (uint32_t tank : { 73u, 66u, 250u, 104u, 268u })
        CHECK(!ShieldGuardApplies(true, true, tank));
}

TEST(shield_guard_block)
{
    CHECK_NEAR(ShieldGuardBlock(25, 0, 0), 25.0, 1e-6);
    CHECK_NEAR(ShieldGuardBlock(25, 10, 2.5f), 37.5, 1e-6);
    CHECK_NEAR(ShieldGuardBlock(25, 100, 0), 100.0, 1e-6);
    CHECK_NEAR(ShieldGuardBlock(25, -50, 0), 0.0, 1e-6);
}

TEST(shield_guard_magic)
{
    CHECK(ShieldGuardMagic(1000, false, 10) == 900);
    CHECK(ShieldGuardMagic(1000, true, 10) == 1000);    // physical
    CHECK(ShieldGuardMagic(1000, false, 0) == 1000);
    CHECK(ShieldGuardMagic(1000, false, 250) == 0);     // clamped
    CHECK(ShieldGuardMagic(-50, false, 10) == -50);
    CHECK(ShieldGuardMagic(2000000000, false, 10) == 1800000000);   // no overflow
}
