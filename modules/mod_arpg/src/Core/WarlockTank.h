// Warlock tank (Dark Apotheosis) maths - change m20b-warlock-tank (owner 2026-12-05). No game headers.
#ifndef ARPG_CORE_WARLOCK_TANK_H
#define ARPG_CORE_WARLOCK_TANK_H

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // Spell-power Vengeance after a hit, built like the core's 5.4 Vengeance (spell_common_vengeance): what is left of the
    // old buff (old x remaining / full duration) plus 1.5% of the hit (x2.5 for a spell hit) x the realm multiplier, and at
    // least 66% of the "equilibrium" (1.5% of the hit x hits per second x 20 s; hits per second = 1 / swing time in seconds,
    // 1/60 for a spell) - all at `pct`% (owner: start at half of the plate tanks); never above `pct`% of maximum health.
    float VengeanceSpAfterHit(float oldAmount, uint32_t remainingMs, uint32_t fullMs, uint32_t damage, bool spellHit,
                              float attackerSwingMs, float realmMultiplier, int pct, uint32_t maxHealth);

    // Demonic Fury from a hit: `perPct` Fury per 1% of maximum health lost (rounded down, at least 0).
    int32_t FuryFromHit(uint32_t damage, uint32_t maxHealth, float perPct);

    // Demonic Slash heal: `pct`% of the damage it dealt.
    uint32_t SlashHeal(uint32_t damage, int pct);

    // Demonic Siphon damage over time (owner 2026-12-06): every application is its own stack with the tick damage it had
    // when applied (snapshot). At most `maxStacks` per enemy; a new one beyond that replaces the oldest.
    struct SiphonStack
    {
        uint32_t perTick = 0;     // damage per tick, fixed at application
        int ticksLeft = 0;
        uint32_t nextAtMs = 0;    // getMSTime of the next tick
        uint64_t order = 0;       // application order (lower = older)
        float healPct = 0.0f;     // lifesteal of this stack's ticks
    };
    void AddSiphonStack(std::vector<SiphonStack>& stacks, SiphonStack const& add, size_t maxStacks);

    // Damage split: `upfrontPct`% at once, the rest as `ticks` equal ticks (rounded down, at least 1 each when there is any).
    void SplitSiphon(uint32_t damage, int upfrontPct, int ticks, uint32_t& upfront, uint32_t& perTick);

    // Demonic Siphon on a single enemy (m20c, owner 2026-12-15): damage x `singleMult` when exactly one enemy is hit, x1
    // otherwise (no enemy, two or more). A multiplier below 1 counts as 1 (the bonus never lowers damage).
    float SiphonTargetMult(int targets, float singleMult);
}

#endif
