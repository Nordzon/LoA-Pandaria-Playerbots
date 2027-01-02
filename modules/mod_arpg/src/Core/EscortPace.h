// m84-escort-pace: how fast an escorted quest NPC moves. No game headers.
#ifndef ARPG_CORE_ESCORTPACE_H
#define ARPG_CORE_ESCORTPACE_H

#include <algorithm>

namespace Arpg::Core
{
    struct EscortPaceRules
    {
        float maxSpeed = 10.0f;     // yd/s, however fast the player runs
        float waitRange = 25.0f;    // yd the player may fall behind before the NPC slows down
    };

    inline constexpr float EscortRunSpeed = 7.0f;       // a player's base run speed: never slower than that while he keeps up
    inline constexpr float EscortWalkSpeed = 2.5f;      // he is falling behind
    inline constexpr float EscortWaitSpeed = 0.25f;     // as good as standing still, but the walk goes on (no pause to undo)

    // playerSpeed = his running speed on foot, bonuses included. A player in front of the NPC is never "behind". While he fights the
    // NPC waits sooner.
    inline float EscortSpeed(float playerSpeed, float distance, bool playerAhead, bool playerFights, EscortPaceRules const& r)
    {
        float const full = std::clamp(playerSpeed, EscortRunSpeed, std::max(EscortRunSpeed, r.maxSpeed));
        float const wait = playerFights ? r.waitRange * 0.6f : r.waitRange;
        if (playerAhead || distance <= wait)
            return full;
        return distance <= wait * 1.3f ? EscortWalkSpeed : EscortWaitSpeed;
    }

    // Each change sends the NPC's movement again: skip the tiny ones.
    inline bool EscortSpeedDiffers(float now, float wanted) { return wanted > now * 1.03f || wanted < now * 0.97f; }
}

#endif
