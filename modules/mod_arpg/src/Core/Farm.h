// Sunsong Ranch farm (change q5-sunsong-farm): one plot's life cycle. Pure rules, no game headers.
// Untilled -> (till) Tilled -> (plant) Growing -> after the grow time: Ripe / Plump / Bursting / Runty or a problem
// (Parched, Infested, Wiggling, Alluring, Smothered, Wild, Tangled) -> (fix) Ripe -> (harvest) Tilled.
// Occupied is an untilled plot with a pest on it (kill it -> Untilled).
#ifndef ARPG_CORE_FARM_H
#define ARPG_CORE_FARM_H

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // Stored as a number in characters.arpg_farm_plot.state: never renumber.
    enum class PlotState : uint8_t
    {
        Untilled = 0, Occupied = 1, Tilled = 2, Growing = 3,
        Ripe = 4, Plump = 5, Bursting = 6, Runty = 7,
        Parched = 8, Infested = 9, Wiggling = 10, Alluring = 11, Smothered = 12, Wild = 13, Tangled = 14,
        Count = 15
    };

    // What the player does to a problem crop (or an occupied plot).
    enum class FarmFix : uint8_t { None = 0, Water, Spray, Kill, Pull };

    struct FarmPlot
    {
        PlotState state = PlotState::Untilled;
        uint32_t crop = 0;          // arpg_farm_crop.crop_id, 0 = none
        uint64_t plantedAt = 0;     // unix seconds
    };

    struct FarmRules
    {
        uint32_t growSeconds = 600;
        uint32_t problemPct = 30;   // chance that a grown crop has a problem (7 kinds, equal share)
        uint32_t burstingPct = 5;   // chance of Bursting (most produce), of the rest
        uint32_t plumpPct = 15;     // chance of Plump (more produce)
        uint32_t runtyPct = 10;     // chance of Runty (normal harvest, no plump)
        uint8_t forcedState = 0;    // a grown or problem PlotState every crop ends in (tutorial crop); 0 = roll
    };

    bool IsValidState(uint32_t raw);
    bool HasCrop(PlotState s);                      // Growing, harvestable or a problem
    bool IsHarvestable(PlotState s);                // Ripe, Plump, Bursting, Runty
    bool IsProblem(PlotState s);                    // the seven problems
    FarmFix FixFor(PlotState s);                    // which fix a state needs (Occupied: Kill), None otherwise

    // The state a grown crop ends in. r1, r2: random numbers 0..99 and any (r2 picks the problem).
    PlotState RollGrowth(FarmRules const& rules, uint32_t r1, uint32_t r2);

    // Growing and grow time over: roll the outcome; true when the plot changed.
    bool Advance(FarmPlot& plot, uint64_t now, FarmRules const& rules, uint32_t r1, uint32_t r2);
    // Seconds until a growing crop is grown (0 = due or not growing).
    uint32_t SecondsToGrown(FarmPlot const& plot, uint64_t now, FarmRules const& rules);

    bool Till(FarmPlot& plot);                      // Untilled -> Tilled
    bool Plant(FarmPlot& plot, uint32_t crop, uint64_t now);   // Tilled -> Growing
    bool ApplyFix(FarmPlot& plot, FarmFix fix);     // right fix: problem -> Ripe, Occupied -> Untilled
    bool Clear(FarmPlot& plot);                     // Dented Shovel: any crop -> Tilled

    // Harvest: how the produce is given. plump = use the crop's "Harvest Plump" spell; casts = how many times.
    struct HarvestPlan { bool ok = false; bool plump = false; uint32_t casts = 0; };
    HarvestPlan Harvest(FarmPlot& plot);            // harvestable -> Tilled

    // Plots a character has: start + the blocks they earned, at most 16.
    uint32_t PlotsUnlocked(uint32_t startPlots, std::vector<uint32_t> const& earnedBlocks);
}

#endif
