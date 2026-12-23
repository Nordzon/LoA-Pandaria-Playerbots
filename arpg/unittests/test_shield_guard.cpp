// Shield Guard (m40-shield-guard, owner 2026-12-23).
#include "TestHarness.h"
#include "ShieldGuard.h"

using namespace Arpg::Core;

TEST(shield_guard_who)
{
    // "protect block" as two digits; on = enabled, tanks, shield, spec, stance
    auto parts = [](bool on, bool tanks, bool shield, uint32_t spec, bool stance = false)
    {
        ShieldGuardParts const p = ShieldGuardFor(on, tanks, shield, spec, stance);
        return (p.protect ? 10 : 0) + (p.block ? 1 : 0);
    };
    for (uint32_t spec : { 71u, 65u, 0u })                  // Arms, Holy Paladin, no spec yet
    {
        CHECK(parts(true, true, true, spec) == 11);
        CHECK(parts(true, false, true, spec) == 11);
        CHECK(parts(true, true, false, spec) == 0);         // no shield
        CHECK(parts(false, true, true, spec) == 0);         // switched off
    }
    for (uint32_t spec : { 73u, 66u })                      // Protection: only with the shield, block stays the core's
    {
        CHECK(parts(true, true, true, spec) == 10);
        CHECK(parts(true, true, false, spec) == 0);
        CHECK(parts(true, false, true, spec) == 0);
    }
    for (uint32_t spec : { 250u, 104u, 268u })              // Blood, Guardian, Brewmaster: always
    {
        CHECK(parts(true, true, false, spec) == 10);
        CHECK(parts(true, true, true, spec) == 10);
        CHECK(parts(true, false, false, spec) == 0);
        CHECK(parts(false, true, false, spec) == 0);
    }
    CHECK(parts(true, true, false, 266, true) == 10);       // warlock in Dark Apotheosis
    CHECK(parts(true, true, true, 266, true) == 11);
    CHECK(parts(true, false, false, 266, true) == 0);
    CHECK(parts(true, true, false, 266, false) == 0);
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
