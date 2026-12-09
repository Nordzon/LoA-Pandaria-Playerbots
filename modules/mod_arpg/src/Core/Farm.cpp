// Sunsong Ranch farm (change q5-sunsong-farm). See Farm.h.
#include "Farm.h"

namespace Arpg::Core
{
    namespace
    {
        PlotState const Problems[] = { PlotState::Parched, PlotState::Infested, PlotState::Wiggling, PlotState::Alluring,
                                       PlotState::Smothered, PlotState::Wild, PlotState::Tangled };
        uint32_t const ProblemCount = sizeof(Problems) / sizeof(Problems[0]);
    }

    bool IsValidState(uint32_t raw) { return raw < uint32_t(PlotState::Count); }

    bool IsHarvestable(PlotState s)
    {
        return s == PlotState::Ripe || s == PlotState::Plump || s == PlotState::Bursting || s == PlotState::Runty;
    }

    bool IsProblem(PlotState s) { return s >= PlotState::Parched && s <= PlotState::Tangled; }

    bool HasCrop(PlotState s) { return s == PlotState::Growing || IsHarvestable(s) || IsProblem(s); }

    FarmFix FixFor(PlotState s)
    {
        switch (s)
        {
            case PlotState::Parched:   return FarmFix::Water;
            case PlotState::Infested:  return FarmFix::Spray;
            case PlotState::Wiggling:
            case PlotState::Alluring:
            case PlotState::Wild:
            case PlotState::Occupied:  return FarmFix::Kill;
            case PlotState::Smothered:
            case PlotState::Tangled:   return FarmFix::Pull;
            default:                   return FarmFix::None;
        }
    }

    PlotState RollGrowth(FarmRules const& rules, uint32_t r1, uint32_t r2)
    {
        if (rules.forcedState && IsValidState(rules.forcedState))
        {
            PlotState const f = PlotState(rules.forcedState);
            if (IsHarvestable(f) || IsProblem(f))
                return f;
        }
        r1 %= 100;
        uint32_t edge = rules.problemPct;
        if (r1 < edge)
            return Problems[r2 % ProblemCount];
        if (r1 < (edge += rules.burstingPct))
            return PlotState::Bursting;
        if (r1 < (edge += rules.plumpPct))
            return PlotState::Plump;
        if (r1 < (edge += rules.runtyPct))
            return PlotState::Runty;
        return PlotState::Ripe;
    }

    bool Advance(FarmPlot& plot, uint64_t now, FarmRules const& rules, uint32_t r1, uint32_t r2)
    {
        if (plot.state != PlotState::Growing || now < plot.plantedAt + rules.growSeconds)
            return false;
        plot.state = RollGrowth(rules, r1, r2);
        return true;
    }

    uint32_t SecondsToGrown(FarmPlot const& plot, uint64_t now, FarmRules const& rules)
    {
        if (plot.state != PlotState::Growing)
            return 0;
        uint64_t const due = plot.plantedAt + rules.growSeconds;
        return now >= due ? 0 : uint32_t(due - now);
    }

    bool Till(FarmPlot& plot)
    {
        if (plot.state != PlotState::Untilled)
            return false;
        plot.state = PlotState::Tilled;
        return true;
    }

    bool Plant(FarmPlot& plot, uint32_t crop, uint64_t now)
    {
        if (plot.state != PlotState::Tilled || !crop)
            return false;
        plot.state = PlotState::Growing;
        plot.crop = crop;
        plot.plantedAt = now;
        return true;
    }

    bool ApplyFix(FarmPlot& plot, FarmFix fix)
    {
        if (fix == FarmFix::None || FixFor(plot.state) != fix)
            return false;
        plot.state = plot.state == PlotState::Occupied ? PlotState::Untilled : PlotState::Ripe;
        return true;
    }

    bool Clear(FarmPlot& plot)
    {
        if (!HasCrop(plot.state))
            return false;
        plot = FarmPlot();
        plot.state = PlotState::Tilled;
        return true;
    }

    HarvestPlan Harvest(FarmPlot& plot)
    {
        HarvestPlan plan;
        if (!IsHarvestable(plot.state))
            return plan;
        plan.ok = true;
        plan.plump = plot.state == PlotState::Plump || plot.state == PlotState::Bursting;
        plan.casts = plot.state == PlotState::Bursting ? 2 : 1;
        plot = FarmPlot();
        plot.state = PlotState::Tilled;
        return plan;
    }

    uint32_t PlotsUnlocked(uint32_t startPlots, std::vector<uint32_t> const& earnedBlocks)
    {
        uint32_t n = startPlots;
        for (uint32_t b : earnedBlocks)
            n += b;
        return n > 16 ? 16 : n;
    }
}
