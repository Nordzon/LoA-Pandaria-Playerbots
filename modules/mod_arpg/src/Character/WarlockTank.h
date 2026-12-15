// m20-warlock-tank (owner 2026-12-04): Dark Apotheosis (114168) gets the passive every other tank spec has - "Demonic Hide"
// (custom 910170, aura 197): Arpg.Warlock.TankCritReductionPct % less chance to be critically hit by any attack while it is up.
#ifndef ARPG_CHARACTER_WARLOCKTANK_H
#define ARPG_CHARACTER_WARLOCKTANK_H

#include <string>

class Player;

namespace Arpg::Character
{
    void InstallWarlockTank();

    // Demonic Siphon (m20b): drains every enemy around, heals, draws the circle and rays. free = no stance / Fury needed
    // (tests: `.arpg warlock siphon <char>`). out = "targets=N damage=N heal=N".
    bool DoSiphon(Player* player, bool free, std::string& out);

    // arpg_warlock_siphon (Demonic Siphon numbers, owner 2026-12-06) - startup and .arpg reload.
    std::string LoadWarlockData();

    // ".siphon data" for ArpgUI's Demonic Siphon tooltip (owner 2026-12-08: real numbers, not an explanation):
    // "ARPGW|siphon|basePerLevel|spellPowerPct|upfrontPct|dotMs|maxStacks|healPct|harvestDamagePct|harvestHealPct|fury|range|
    //  singleTargetMult" (m20c: the last field)
    std::string SiphonDataLine();

    // m20c-warlock-tank-dps: "slash_charges=N slash_recharge_ms=N soulfire_cast_ms=N molten_core=0|1" (Soul Fire's cast time
    // after the character's spell mods, so a Molten Core on them shows 0).
    std::string WarlockInfo(Player* player);
    // Test: the character casts Soul Fire (triggered, instant) at the nearest enemy within 30 yd - the instant-crit rule fires.
    bool CastTestSoulFire(Player* player, std::string& out);
    // Test: the character summons a Wild Imp (104317, triggered) at the nearest enemy within 30 yd.
    bool SummonTestImp(Player* player, std::string& out);
    // "mob=E owner_threat=N imps=N imp_threat=N owner_ahead=0|1": the nearest enemy with a threat list - the character's threat
    // and its imps' (owner_ahead = above 130% of the imps', what a ranged unit needs to pull).
    std::string ImpThreatLine(Player* player);
}

#endif
