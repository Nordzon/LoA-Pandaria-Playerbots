// m54-superunique-movement: skills that move the player while a ground shape fills - pure rules, no game headers.
// They never take control away: suction and wind add drift, Shockwave is a short hop, Displace a blink.
#ifndef ARPG_CORE_MOVES_H
#define ARPG_CORE_MOVES_H

#include "GroundShapes.h"

#include <cstdint>
#include <string>

namespace Arpg::Core
{
    enum class MoveSkill { None = -1, Undertow, Shockwave, Crosswind, Displace, Hook, Headwind, Carousel, Trade };
    int const MoveSkillCount = 8;

    MoveSkill MoveFromName(std::string const& name);   // None if it is not one
    char const* MoveName(MoveSkill m);
    // The one a Superunique has (stable per id).
    MoveSkill MoveFor(uint32_t superuniqueId);
    // The shape that fills meanwhile: circle (around the monster), nova, checkers, meteors, lane, wall, cones, half-moon.
    GroundShape MoveShape(MoveSkill m);
    // The drifting ones can be interrupted, the sudden ones not.
    bool MoveCanBeKicked(MoveSkill m);
    // Every `every`-th ground skill (count = how many went before in this fight); 0 = never.
    bool MoveDue(uint32_t count, uint32_t every);
    // When the hop / blink happens: halfway, but with at least reactMs left to find a safe spot.
    uint32_t MoveAtMs(uint32_t castMs, uint32_t reactMs);
    // Half-moon of Trade Places: reaches past a player this far away.
    float TradeSize(float size, float distance);
    // Drift in yd/s: never more than maxPct % of what the player can run right now (0 = cannot move: no drift either).
    float DriftSpeed(float speed, float runSpeed, int maxPct);
}

#endif
