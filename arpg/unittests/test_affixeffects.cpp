// Effect affixes (task 4.3): names, totals with caps, proc roll, crushing blow, phoenix, absorb pool.
#include "TestHarness.h"
#include "AffixEffects.h"

using namespace Arpg::Core;

TEST(effects_names_round_trip)
{
    for (int i = 1; i < int(Effect::Count); ++i)
        CHECK(EffectFromName(EffectName(Effect(i))) == Effect(i));   // every effect has a unique name
    CHECK(EffectFromName("strength") == Effect::None);              // flat stats are not effects
    CHECK(EffectFromName("leech_pct") == Effect::LeechPct);
    CHECK(EffectFromName("proc_frost_nova") == Effect::ProcFrostNova);
}

TEST(effects_totals_and_caps)
{
    EffectTotals t;
    t.Add(Effect::MoveSpeedPct, 1000); t.Add(Effect::MoveSpeedPct, 1000); t.Add(Effect::MoveSpeedPct, 1500);
    CHECK_EQ(t.Raw(Effect::MoveSpeedPct), 3500);
    CHECK_EQ(t.Get(Effect::MoveSpeedPct), 3000);                    // 30% cap
    t.Remove(Effect::MoveSpeedPct, 1500);
    CHECK_EQ(t.Get(Effect::MoveSpeedPct), 2000);
    t.Add(Effect::LeechPct, 300);
    CHECK_EQ(t.Get(Effect::LeechPct), 300);
    t.Add(Effect::LeechPct, 5000);
    CHECK_EQ(t.Get(Effect::LeechPct), 2000);                        // 20% cap
    CHECK(t.Any());
    EffectTotals e;
    CHECK(!e.Any());
    e.Add(Effect::None, 5);
    CHECK(!e.Any());
}

TEST(effects_math)
{
    CHECK_EQ(PctOf(1000, 250), 25u);                                // 2.5% of 1000
    CHECK_EQ(PctOf(1000, -5), 0u);
    CHECK(ProcRoll(500, 499, false));
    CHECK(!ProcRoll(500, 500, false));
    CHECK(ProcRoll(1, 9999, true));                                 // forced (tests)
    CHECK(!ProcRoll(0, 0, true));                                   // no affix, no proc even when forced
    CHECK_EQ(CrushingBlowDamage(100000, false, 50000), 10000u);     // 10% of current health
    CHECK_EQ(CrushingBlowDamage(1000000, true, 50000), 25000u);     // bosses: 2.5%
    CHECK_EQ(CrushingBlowDamage(1000000, false, 100), 300u);        // capped at 3x the hit
}

TEST(effects_phoenix_and_absorb)
{
    PhoenixResult p = Phoenix(5000, 3000, 10000, 2000, true);       // lethal, ready
    CHECK(p.triggered);
    CHECK_EQ(p.damage, 2999u);                                      // leaves 1 HP
    CHECK_EQ(p.heal, 2000u);                                        // 20% of max
    CHECK(!Phoenix(2000, 3000, 10000, 2000, true).triggered);       // not lethal
    CHECK(!Phoenix(5000, 3000, 10000, 2000, false).triggered);      // on cooldown
    uint32_t pool = 300;
    CHECK_EQ(AbsorbFromPool(200, pool), 0u);
    CHECK_EQ(pool, 100u);
    CHECK_EQ(AbsorbFromPool(250, pool), 150u);
    CHECK_EQ(pool, 0u);
}

// m24-exotic-crafting: proc rank scale (owner 2026-12-10), damage averaging, chance cap, global cooldown.
TEST(procs_rank_windows)
{
    ProcRankTable t;
    CHECK(ProcKindOf(Effect::ProcFireNova) == ProcKind::Hit);
    CHECK(ProcKindOf(Effect::CrushingBlowPct) == ProcKind::Hit);
    CHECK(ProcKindOf(Effect::DotProcSpread) == ProcKind::Dot);
    CHECK(ProcKindOf(Effect::HealNovaHoly) == ProcKind::Heal);
    CHECK(ProcKindOf(Effect::LeechPct) == ProcKind::None);
    ProcRank const& h3 = t.Row(ProcKind::Hit, 3);
    CHECK_EQ(h3.chanceMin, 4000); CHECK_EQ(h3.chanceMax, 5000); CHECK_EQ(h3.damage, 9000);
    ProcRank const& d1 = t.Row(ProcKind::Dot, 1);
    CHECK_EQ(d1.chanceMin, 1000); CHECK_EQ(d1.chanceMax, 1500); CHECK_EQ(d1.damage, 4000);
    ProcRank const& d6 = t.Row(ProcKind::Dot, 6);
    CHECK_EQ(d6.chanceMin, 3500); CHECK_EQ(d6.chanceMax, 4000); CHECK_EQ(d6.damage, 12000);
    ProcRank const& e6 = t.Row(ProcKind::Heal, 6);
    CHECK_EQ(e6.chanceMin, 8000); CHECK_EQ(e6.chanceMax, 9000);
    CHECK_EQ(t.Row(ProcKind::Hit, 6).damage, 15000);
    CHECK_EQ(ProcRankForTier(7), 6);                                 // Ascended = rank 6
    CHECK_EQ(ProcRankForTier(2), 2);
    CHECK_EQ(ProcRankForBracket(t, 10), 1);
    CHECK_EQ(ProcRankForBracket(t, 30), 2);
    CHECK_EQ(ProcRankForBracket(t, 70), 4);
    CHECK_EQ(ProcRankForBracket(t, 80), 5);
    CHECK_EQ(ProcRankForBracket(t, 90), 6);
}

TEST(procs_rolls_stay_in_window)
{
    ProcRankTable t;
    ProcRank const& h3 = t.Row(ProcKind::Hit, 3);
    CHECK_EQ(RollProcChance(h3, 0.0), 4000);
    CHECK_EQ(RollProcChance(h3, 0.999999), 5000);
    for (double u = 0.0; u < 1.0; u += 0.0137)
    {
        int32_t c = RollProcChance(h3, u);
        CHECK(InProcWindow(h3, c));
        CHECK_EQ(c % 10, 0);                                         // tenths of a percent
        int32_t d = RollProcDamage(t, h3, u);
        CHECK(d >= 8100 && d <= 9900);                               // 90% +- 10%
    }
    CHECK(!InProcWindow(h3, 300));                                   // an old 3% line is outside: migrated
    CHECK_EQ(ProcDamage(8000, 15000), 12000u);                       // 150% of 8000 power
}

TEST(procs_totals_average_damage_and_cap)
{
    EffectTotals t;
    t.Add(Effect::ProcFireNova, 6000, 9000);
    t.Add(Effect::ProcFireNova, 7000, 13000);
    CHECK_EQ(t.Get(Effect::ProcFireNova), 10000);                   // 130% chance capped at 100%
    CHECK_EQ(t.Damage(Effect::ProcFireNova), 11000);                // average of 90% and 130%
    t.Remove(Effect::ProcFireNova, 7000, 13000);
    CHECK_EQ(t.Get(Effect::ProcFireNova), 6000);
    CHECK_EQ(t.Damage(Effect::ProcFireNova), 9000);
    t.Remove(Effect::ProcFireNova, 6000, 9000);
    CHECK_EQ(t.Damage(Effect::ProcFireNova), 0);
    CHECK(ProcCooldownReady(1000, 1000));
    CHECK(!ProcCooldownReady(999, 1000));
    CHECK(ProcCooldownReady(5u, 0xFFFFFFF0u));                       // wrap-safe
}

// m41-damage-wards (owner 2026-12-23)
TEST(damage_wards)
{
    CHECK(EffectFromName("phys_dr_pct") == Effect::PhysDrPct);
    CHECK(EffectFromName("magic_dr_pct") == Effect::MagicDrPct);
    CHECK_EQ(int(Effect::PhysDrPct), 51);                           // the client patch's row ids use these numbers
    CHECK_EQ(int(Effect::MagicDrPct), 52);
    CHECK(WardEffect(true) == Effect::PhysDrPct);
    CHECK(WardEffect(false) == Effect::MagicDrPct);
    EffectTotals t;
    t.Add(Effect::PhysDrPct, 1000);                                 // shield + neck + two rings
    for (int i = 0; i < 3; ++i)
        t.Add(Effect::PhysDrPct, 500);
    CHECK_EQ(t.Get(Effect::PhysDrPct), 2500);
    CHECK_EQ(t.Get(Effect::MagicDrPct), 0);
    t.Add(Effect::PhysDrPct, 9000);
    CHECK_EQ(t.Get(Effect::PhysDrPct), 5000);                       // cap
    CHECK_EQ(AfterWard(1000, 1000), 900u);
    CHECK_EQ(AfterWard(1000, 0), 1000u);
    CHECK_EQ(AfterWard(0, 1000), 0u);
    CHECK_EQ(AfterWard(1000, 20000), 0u);
    CHECK_EQ(AfterWard(4000000000u, 1000), 3600000000u);            // no overflow
}

// m69-malefic (owner 2026-12-28)
TEST(malefic)
{
    CHECK(EffectFromName("spell_dmg_pct") == Effect::SpellDmgPct);
    CHECK_EQ(int(Effect::SpellDmgPct), 53);                         // the client patch's row ids use this number
    EffectTotals t;
    t.Add(Effect::SpellDmgPct, 1500);                               // main hand + off hand add up
    t.Add(Effect::SpellDmgPct, 1500);
    CHECK_EQ(t.Get(Effect::SpellDmgPct), 3000);
    CHECK_EQ(CasterWeight(30, true, 300), 90u);
    CHECK_EQ(CasterWeight(30, false, 300), 30u);
    CHECK_EQ(CasterWeight(30, true, 0), 0u);
}
