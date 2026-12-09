// Sunsong Ranch farm (change q5-sunsong-farm).
#include "TestHarness.h"
#include "Farm.h"

using namespace Arpg::Core;

TEST(farm_till_plant_grow_harvest)                         // Scenario: a grown crop can be harvested
{
    FarmRules rules; rules.growSeconds = 600; rules.problemPct = 0; rules.burstingPct = 0; rules.plumpPct = 0; rules.runtyPct = 0;
    FarmPlot p;
    CHECK(!Plant(p, 1, 100));                              // untilled: no planting
    CHECK(Till(p));
    CHECK(p.state == PlotState::Tilled);
    CHECK(!Till(p));
    CHECK(Plant(p, 7, 1000));
    CHECK(p.state == PlotState::Growing);
    CHECK_EQ(p.crop, 7u);
    CHECK_EQ(SecondsToGrown(p, 1300, rules), 300u);
    CHECK(!Advance(p, 1599, rules, 0, 0));                 // owner: 10 minutes
    CHECK(Advance(p, 1600, rules, 0, 0));
    CHECK(p.state == PlotState::Ripe);
    HarvestPlan h = Harvest(p);
    CHECK(h.ok);
    CHECK(!h.plump);
    CHECK_EQ(h.casts, 1u);
    CHECK(p.state == PlotState::Tilled);
    CHECK_EQ(p.crop, 0u);
    CHECK(!Harvest(p).ok);
}

TEST(farm_growth_roll_bands)
{
    FarmRules r; r.problemPct = 30; r.burstingPct = 5; r.plumpPct = 15; r.runtyPct = 10;
    CHECK(IsProblem(RollGrowth(r, 0, 0)));
    CHECK(RollGrowth(r, 29, 0) == PlotState::Parched);
    CHECK(RollGrowth(r, 29, 6) == PlotState::Tangled);
    CHECK(RollGrowth(r, 29, 7) == PlotState::Parched);     // r2 wraps over the 7 problems
    CHECK(RollGrowth(r, 30, 0) == PlotState::Bursting);
    CHECK(RollGrowth(r, 35, 0) == PlotState::Plump);
    CHECK(RollGrowth(r, 49, 0) == PlotState::Plump);
    CHECK(RollGrowth(r, 50, 0) == PlotState::Runty);
    CHECK(RollGrowth(r, 60, 0) == PlotState::Ripe);
    CHECK(RollGrowth(r, 199, 0) == PlotState::Ripe);       // r1 is taken mod 100
}

TEST(farm_problem_needs_its_fix)                           // Scenario: a problem must be fixed first
{
    FarmPlot p; p.state = PlotState::Parched; p.crop = 3;
    CHECK(!Harvest(p).ok);
    CHECK(!ApplyFix(p, FarmFix::Spray));
    CHECK(p.state == PlotState::Parched);
    CHECK(ApplyFix(p, FarmFix::Water));
    CHECK(p.state == PlotState::Ripe);
    CHECK_EQ(p.crop, 3u);
    CHECK(FixFor(PlotState::Infested) == FarmFix::Spray);
    CHECK(FixFor(PlotState::Wiggling) == FarmFix::Kill);
    CHECK(FixFor(PlotState::Alluring) == FarmFix::Kill);
    CHECK(FixFor(PlotState::Wild) == FarmFix::Kill);
    CHECK(FixFor(PlotState::Smothered) == FarmFix::Pull);
    CHECK(FixFor(PlotState::Tangled) == FarmFix::Pull);
    CHECK(FixFor(PlotState::Runty) == FarmFix::None);      // runty: just harvest
    CHECK(FixFor(PlotState::Ripe) == FarmFix::None);
    FarmPlot o; o.state = PlotState::Occupied;
    CHECK(!Till(o));
    CHECK(ApplyFix(o, FarmFix::Kill));
    CHECK(o.state == PlotState::Untilled);
}

TEST(farm_harvest_yield_kinds)
{
    FarmPlot p; p.state = PlotState::Plump; p.crop = 1;
    HarvestPlan h = Harvest(p);
    CHECK(h.plump); CHECK_EQ(h.casts, 1u);
    p.state = PlotState::Bursting; p.crop = 1;
    h = Harvest(p);
    CHECK(h.plump); CHECK_EQ(h.casts, 2u);
    p.state = PlotState::Runty; p.crop = 1;
    h = Harvest(p);
    CHECK(h.ok); CHECK(!h.plump); CHECK_EQ(h.casts, 1u);
}

TEST(farm_clear_and_states)
{
    FarmPlot p; p.state = PlotState::Wild; p.crop = 2; p.plantedAt = 5;
    CHECK(Clear(p));
    CHECK(p.state == PlotState::Tilled);
    CHECK_EQ(p.crop, 0u);
    CHECK(!Clear(p));
    CHECK(IsValidState(14));
    CHECK(!IsValidState(15));
    CHECK(HasCrop(PlotState::Growing));
    CHECK(!HasCrop(PlotState::Tilled));
}

TEST(farm_plots_unlocked)                                  // Scenario: a quest opens more plots
{
    CHECK_EQ(PlotsUnlocked(4, {}), 4u);
    CHECK_EQ(PlotsUnlocked(4, { 4 }), 8u);
    CHECK_EQ(PlotsUnlocked(4, { 4, 4, 4, 4 }), 16u);       // never more than 16
    CHECK_EQ(PlotsUnlocked(0, {}), 0u);
}

TEST(farm_forced_state)                                    // Scenario: the tutorial crop always comes up Parched
{
    FarmRules r; r.problemPct = 0; r.forcedState = uint8_t(PlotState::Parched);
    CHECK(RollGrowth(r, 99, 0) == PlotState::Parched);
    CHECK(RollGrowth(r, 0, 3) == PlotState::Parched);
    r.forcedState = uint8_t(PlotState::Plump);
    CHECK(RollGrowth(r, 99, 0) == PlotState::Plump);
    r.forcedState = uint8_t(PlotState::Tilled);            // not a grown state: ignored, normal roll
    CHECK(RollGrowth(r, 99, 0) == PlotState::Ripe);
    r.forcedState = 200;                                   // not a state: ignored
    CHECK(RollGrowth(r, 99, 0) == PlotState::Ripe);
    FarmPlot p; Till(p); Plant(p, 11, 0);
    r.forcedState = uint8_t(PlotState::Parched); r.growSeconds = 15;
    CHECK(!Advance(p, 14, r, 99, 0));
    CHECK(Advance(p, 15, r, 99, 0));
    CHECK(p.state == PlotState::Parched);
    CHECK(ApplyFix(p, FarmFix::Water));
    CHECK(p.state == PlotState::Ripe);
}
