// Vows (change m17-vows).
#include "TestHarness.h"
#include "Vows.h"

using namespace Arpg::Core;

TEST(vow_slots_by_level)                                  // owner: first Vow at 20, second at 80
{
    CHECK_EQ(VowSlotsAt(19, 20, 80), 0);
    CHECK_EQ(VowSlotsAt(20, 20, 80), 1);
    CHECK_EQ(VowSlotsAt(79, 20, 80), 1);
    CHECK_EQ(VowSlotsAt(80, 20, 80), 2);
    CHECK_EQ(VowSlotsAt(90, 20, 0), 1);                   // second slot off
}

TEST(vow_switch_cooldown)                                 // Scenario: switching too soon
{
    CHECK_EQ(VowSwitchWait(1000, 0, 300), 0u);            // never switched
    CHECK_EQ(VowSwitchWait(1000, 900, 300), 200u);
    CHECK_EQ(VowSwitchWait(1200, 900, 300), 0u);
    CHECK_EQ(VowSwitchWait(1000, 900, 0), 0u);
}

TEST(vow_auras_sum_per_spell)                              // two slots on one carrier spell
{
    auto m = SumVowAuras({ { 33779, 20 }, { 37075, 20 }, { 33779, -20 }, { 0, 5 } });
    CHECK_EQ(m.size(), size_t(1));                        // damage done +20 -20 = gone; spell 0 ignored
    CHECK_EQ(m[37075], 20);
    auto n = SumVowAuras({ { 43833, -15 } });
    CHECK_EQ(n[43833], -15);
}

TEST(vow_external_heal_scaling)                            // Bloodbound: heals from others -30%
{
    CHECK_EQ(ScaleExternalHeal(1000, -30), 700u);
    CHECK_EQ(ScaleExternalHeal(1000, 0), 1000u);
    CHECK_EQ(ScaleExternalHeal(1000, -150), 0u);
}

TEST(vow_mana_requirement)                                 // m17b: mana Vows only for specs that spend mana
{
    CHECK(VowAllowed("", 4, 0));                           // anyone
    CHECK(!VowAllowed("mana", 4, 260));                    // Rogue
    CHECK(!VowAllowed("mana", 6, 250));                    // Death Knight
    CHECK(VowAllowed("mana", 5, 256));                     // Priest
    CHECK(!VowAllowed("mana", 11, 103));                   // Feral
    CHECK(VowAllowed("mana", 11, 105));                    // Restoration Druid
    CHECK(VowAllowed("mana", 10, 270));                    // Mistweaver
    CHECK(!VowAllowed("mana", 10, 269));                   // Windwalker
    CHECK(VowAllowed("no_mana", 1, 71));                   // Arms
    CHECK(!VowAllowed("no_mana", 8, 62));                  // Arcane
    CHECK(!VowAllowed("weird", 8, 62));                    // unknown rule refuses
}

#include "AffixEffects.h"

TEST(vow_negative_move_speed)                              // Juggernaut -10% movement speed
{
    EffectTotals t;
    t.Add(Effect::MoveSpeedPct, -1000);
    CHECK_EQ(t.Get(Effect::MoveSpeedPct), -1000);
    t.Add(Effect::MoveSpeedPct, -9000);
    CHECK_EQ(t.Get(Effect::MoveSpeedPct), -5000);          // never slower than half speed
    EffectTotals u;
    u.Add(Effect::ArmorPct, -500);
    CHECK_EQ(u.Get(Effect::ArmorPct), 0);                  // other effects stay non-negative
}
