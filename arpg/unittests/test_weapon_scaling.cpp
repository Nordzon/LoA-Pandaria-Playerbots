// Death Knight weapon scaling (m32-dk-weapon-scaling, owner 2026-12-12).
#include "TestHarness.h"
#include "WeaponScaling.h"

using namespace Arpg::Core;

TEST(weapon_factor_reference_is_today)
{
    // Level 30 DK, AP 280, the reference weapon itself: today's damage.
    CHECK_NEAR(WeaponFactor(32.6, true, 280, 32.6, 1.0, 50, 200), 1.0, 1e-9);
    CHECK_NEAR(WeaponFactor(32.6, false, 280, 32.6, 1.0, 50, 200), 1.0, 1e-9);
}

TEST(weapon_factor_follows_a_weapon_strike)
{
    // +30% weapon dps: the strike (dps + AP/14) grows by the weapon's share of it, the factor likewise.
    double strikeRef = 30.0 + 280.0 / 14.0, strikeNew = 39.0 + 280.0 / 14.0;
    CHECK_NEAR(WeaponFactor(39.0, true, 280, 30.0, 1.0, 50, 200), strikeNew / strikeRef, 1e-9);
    // Cruel 25% at the reference weapon: +25%, as on Obliterate.
    CHECK_NEAR(WeaponFactor(30.0, true, 280, 30.0, 1.25, 50, 200), 1.25, 1e-9);
    // A weaker (green) weapon lowers it like a Warrior's strike (owner: no gameplay floor).
    CHECK(WeaponFactor(24.0, true, 280, 30.0, 1.0, 50, 200) < 0.9);
}

TEST(weapon_factor_safety_clamps)
{
    CHECK_NEAR(WeaponFactor(0.0, true, 0, 30.0, 1.0, 50, 200), 0.5, 1e-9);     // no weapon, no AP: safety floor
    CHECK_NEAR(WeaponFactor(300.0, true, 0, 30.0, 1.25, 50, 200), 2.0, 1e-9);  // absurd weapon: cap
    CHECK_NEAR(WeaponFactor(50.0, true, 100, 0.0, 1.0, 50, 200), 1.0, 1e-9);   // unknown reference: unchanged
}

TEST(weapon_reference_lookup)
{
    std::vector<WeaponRefRow> rows = { { 30, 32.0, 24.0 }, { 10, 12.0, 9.0 }, { 20, 22.0, 17.0 } };
    CHECK_NEAR(ReferenceDps(rows, 20, true), 22.0, 1e-9);
    CHECK_NEAR(ReferenceDps(rows, 20, false), 17.0, 1e-9);
    CHECK_NEAR(ReferenceDps(rows, 25, true), 27.0, 1e-9);   // between rows
    CHECK_NEAR(ReferenceDps(rows, 5, true), 12.0, 1e-9);    // below the table
    CHECK_NEAR(ReferenceDps(rows, 90, false), 24.0, 1e-9);  // above the table
    CHECK_NEAR(ReferenceDps({}, 30, true), 0.0, 1e-9);
}

TEST(enhancement_spell_power_follows_the_weapon)
{
    CHECK_EQ(WeaponSpellPowerPct(65, 1.0, 1.0, 100, 100, 200), 65);    // a normal weapon: stock
    CHECK_EQ(WeaponSpellPowerPct(65, 1.4, 1.0, 100, 100, 200), 91);    // as much as a strike gains
    CHECK_EQ(WeaponSpellPowerPct(65, 1.0, 1.2, 100, 100, 200), 78);    // Cruel 20%
    CHECK_EQ(WeaponSpellPowerPct(65, 1.4, 1.0, 50, 100, 200), 78);     // half strength
    CHECK_EQ(WeaponSpellPowerPct(65, 1.4, 1.2, 0, 100, 200), 65);      // off
    CHECK_EQ(WeaponSpellPowerPct(65, 9.0, 1.0, 100, 100, 200), 130);   // cap
}

TEST(enhancement_weak_weapon_never_below_stock)
{
    CHECK_EQ(WeaponSpellPowerPct(65, 0.1, 1.0, 100, 100, 200), 65);    // owner: no weapon makes them weaker
    CHECK_EQ(WeaponSpellPowerPct(65, 0.8, 1.2, 100, 100, 200), 78);    // and Cruel on it still counts in full
    CHECK_EQ(WeaponSpellPowerPct(60, 0.1, 1.0, 100, 50, 200), 30);     // a lower floor is possible by config
}

TEST(enhancement_both_hands_count)
{
    CHECK_NEAR(DualWieldDps(30.0, 30.0), 30.0, 1e-9);   // two equal weapons = one of them
    CHECK_NEAR(DualWieldDps(30.0, -1.0), 30.0, 1e-9);   // shield / nothing: the main hand alone
    CHECK_NEAR(DualWieldDps(30.0, 15.0), 25.0, 1e-9);   // the off hand counts half
}
