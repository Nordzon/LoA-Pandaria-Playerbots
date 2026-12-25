// Death Knight weapon scaling - pure rules (change m32-dk-weapon-scaling, owner 2026-12-12: "weapon damage scaling into
// all skills, make sure it doesn't get overtuned"). No game headers.
//
// Weapon-blind DK damage (Death Coil, diseases, Death and Decay, pets...) is multiplied by the weapon factor: how much a
// normalized weapon strike with the DK's weapon differs from one with the reference (blue) weapon of his level.
//   factor = totalPct x (W + A) / (Wr + A), clamped to [floor, cap]
//   W  = weapon dps x speed, Wr = reference dps x speed, A = AP / 14 x speed; speed 3.3 (2H) / 2.4 (1H)
// At the reference weapon with no weapon damage % the factor is 1 (today's damage); a better weapon or Cruel raises the
// weapon-blind skills exactly as much as Obliterate, never more.
#ifndef ARPG_CORE_WEAPONSCALING_H
#define ARPG_CORE_WEAPONSCALING_H

#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    struct WeaponRefRow
    {
        uint32_t level = 0;
        double dps2h = 0.0;
        double dps1h = 0.0;
    };

    // Reference dps for a level: the row of that level, else linear between the nearest rows around it, else the nearest
    // row. Rows need not be sorted. 0 when the table is empty.
    double ReferenceDps(std::vector<WeaponRefRow> const& rows, uint32_t level, bool twoHand);

    // weaponDps: the main hand's base dps (no AP, no % mods); totalPct: the main hand's damage % multiplier (1.0 = none,
    // 1.25 = Cruel 25%). floorPct / capPct in % (50 / 200). Returns 1.0 when the reference is unknown.
    double WeaponFactor(double weaponDps, bool twoHand, double attackPower, double refDps, double totalPct,
                        uint32_t floorPct, uint32_t capPct);

    // m49 Enhancement shaman: both hands as one dps; the off hand counts half, as its strikes do. offDps < 0 = no weapon there.
    double DualWieldDps(double mainDps, double offDps);
    // m49: the spell power percentage of attack power (Mental Quickness, stock 65) raised by the weapon. weaponPart =
    // the weapon against the normal one (WeaponFactor without weapon damage %), counted as at least floorPct (100: a weak
    // weapon never costs anything, owner 2026-12-25); totalPct = weapon damage % (Cruel 25% = 1.25) on top, so affixes always
    // count. strengthPct = share of the difference carried over (100 = all, 0 = stock); cap in % of the stock value.
    int WeaponSpellPowerPct(int stockPct, double weaponPart, double totalPct, uint32_t strengthPct, uint32_t floorPct,
                            uint32_t capPct);
}

#endif
