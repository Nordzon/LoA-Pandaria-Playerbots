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
    // m56: yards behind the monster where lane, half-moon and the single cone start - at its own middle they would leave whoever
    // stands inside it safe (hit margin).
    float SetBack(GroundShape s);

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

    // m18 (owner 2026-12-04): four different picks out of n for a Superunique id - [0],[1] its big (slow) shapes, [2],[3] its
    // small (fast) ones, so the small ones never repeat a big shape. Stable per id. n < 4: as many different as there are
    // (n >= 2: the small pair reuses the big pair in the other order; n < 2: all 0).
    void PickFour(uint32_t id, uint32_t salt, uint32_t n, uint32_t out[4]);

    // m18: the small skill's hit - `pct`% of MAXIMUM health (may kill), the companion `companionPct`% of that.
    uint32_t MechanicHitMax(uint32_t maxHealth, int pct, bool companion, int companionPct);

    // m19b (owner 2026-12-04): a ground skill's hit after the target's "damage taken" effects that cover physical damage
    // (general and physical-only cooldowns / passives, multiplied: 900 x 0.8 x 0.8 = 576). `mult` = their product (clamped
    // 0..2; above 1 = more damage taken, e.g. Glass Cannon). Never more than `cap` (big skills: health - 1, never lethal).
    uint32_t ReducedHit(uint32_t damage, float mult, uint32_t cap);

    // m18: what the Superunique casts at step `step` of its cycle (0 small A, 1 big A, 2 small B, 3 big B, repeat).
    // smallOn = false: only big skills (the old rotation). Out: small = a small skill; which = 0 (A) or 1 (B).
    void MechanicStep(uint32_t step, bool smallOn, bool& isSmall, int& which);

    // m18: crowd control on a Superunique - the reduction (percent) of the `index`-th one in a row (0 = the first), from the
    // tier list (e.g. 70, 90, 99; beyond the list the last). Empty list = 0. And the remaining duration (at least minMs).
    int CcReductionPct(uint32_t index, std::vector<int> const& tiers);
    int32_t CcReducedMs(int32_t ms, int pct, int32_t minMs);
    // m31: crowd control from one Superunique on one player (owner 2026-12-12: "during a 30 second window, every subsequent
    // CC from the same superunique on the player will be reduced by 50%"). The first one opens the window and is full;
    // every later one while the window (windowMs from that first one) is open is `pct` % shorter. After it closes, the next
    // one is full again and opens a new window. Returns the reduction (0 or pct). Times are getMSTime() values (wrap-safe).
    struct PlayerCcWindow { bool open = false; uint32_t startMs = 0; };
    int PlayerCcPct(PlayerCcWindow& w, uint32_t nowMs, uint32_t windowMs, int pct);
    // Parses "70,90,99" (values clamped 0-100; junk skipped).
    std::vector<int> ParsePctList(char const* text);
}

#endif
