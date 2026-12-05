// Warlock tank (Dark Apotheosis) maths - change m20b-warlock-tank (owner 2026-12-05). No game headers.
#ifndef ARPG_CORE_WARLOCK_TANK_H
#define ARPG_CORE_WARLOCK_TANK_H

#include <cstdint>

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
}

#endif
