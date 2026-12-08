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
    // "ARPGW|siphon|basePerLevel|spellPowerPct|upfrontPct|dotMs|maxStacks|healPct|harvestDamagePct|harvestHealPct|fury|range"
    std::string SiphonDataLine();
}

#endif
