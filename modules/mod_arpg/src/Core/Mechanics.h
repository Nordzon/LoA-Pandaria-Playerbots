// Superunique ground mechanics - pure rules (change m13-superunique-mechanics, owner 2026-11-30). No game headers.
#ifndef ARPG_CORE_MECHANICS_H
#define ARPG_CORE_MECHANICS_H

#include "GroundShapes.h"

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // Where a shape goes: on the player, around the Superunique, or from the Superunique to the player (aimed).
    enum class ShapeAnchor { OnPlayer, OnMob, MobToPlayer };
    ShapeAnchor AnchorOf(GroundShape shape);

    // The damage zone: every drawn circle shrunk to `pct`% of its radius (owner: 5% smaller, nothing hidden).
    std::vector<GroundCircle> HitCircles(std::vector<GroundCircle> const& drawn, int pct);

    // A hit: `pct`% of current health, the companion `companionPct`% of that; never the whole bar (at least 1 left).
    uint32_t MechanicHit(uint32_t currentHealth, int pct, bool companion, int companionPct);

    // Stuns last at most capMs (owner: max 2 s, so 3 s remain to leave a following ground mechanic).
    uint32_t CappedStunMs(uint32_t ms, uint32_t capMs);

    // Two different picks out of n for a Superunique id (stable: the same Superunique always gets the same two).
    // n < 2 -> both 0.
    void PickTwo(uint32_t id, uint32_t salt, uint32_t n, uint32_t& first, uint32_t& second);

    // Cast time by player level (owner 2026-11-30: "we learn the game and we get better"): baseMs up to baseLevel, then
    // stepMs shorter every stepLevels levels (5000 at 10, -200 per 10 -> 3400 at 90), never below minMs.
    uint32_t MechanicCastMs(uint32_t baseMs, int level, int baseLevel, uint32_t stepMs, int stepLevels, uint32_t minMs);

    // Cone length so its largest circle lands on the player at `distance` (circle centres at 0.92 of the length).
    float ConeLengthFor(float distance, float minLen, float maxLen);
}

#endif
