// Death Knight weapon scaling - pure rules (m32-dk-weapon-scaling). See WeaponScaling.h.
#include "WeaponScaling.h"

#include <algorithm>

namespace Arpg::Core
{
    double ReferenceDps(std::vector<WeaponRefRow> const& rows, uint32_t level, bool twoHand)
    {
        WeaponRefRow const* below = nullptr;
        WeaponRefRow const* above = nullptr;
        for (WeaponRefRow const& r : rows)
        {
            if (r.level == level)
                return twoHand ? r.dps2h : r.dps1h;
            if (r.level < level && (!below || r.level > below->level))
                below = &r;
            if (r.level > level && (!above || r.level < above->level))
                above = &r;
        }
        auto dps = [twoHand](WeaponRefRow const* r) { return twoHand ? r->dps2h : r->dps1h; };
        if (below && above)
        {
            double t = double(level - below->level) / double(above->level - below->level);
            return dps(below) + (dps(above) - dps(below)) * t;
        }
        if (below)
            return dps(below);
        if (above)
            return dps(above);
        return 0.0;
    }

    double WeaponFactor(double weaponDps, bool twoHand, double attackPower, double refDps, double totalPct,
                        uint32_t floorPct, uint32_t capPct)
    {
        if (refDps <= 0.0)
            return 1.0;
        double const speed = twoHand ? 3.3 : 2.4;
        double const a = std::max(0.0, attackPower) / 14.0 * speed;
        double const w = std::max(0.0, weaponDps) * speed;
        double const wr = refDps * speed;
        double f = std::max(0.0, totalPct) * (w + a) / (wr + a);
        double const lo = floorPct / 100.0;
        double const hi = std::max(lo, capPct / 100.0);
        return std::min(hi, std::max(lo, f));
    }

    double DualWieldDps(double mainDps, double offDps)
    {
        return offDps < 0.0 ? mainDps : (mainDps + 0.5 * offDps) / 1.5;
    }

    int WeaponSpellPowerPct(int stockPct, double weaponPart, double totalPct, uint32_t strengthPct, uint32_t floorPct,
                            uint32_t capPct)
    {
        double const factor = std::max(weaponPart, floorPct / 100.0) * std::max(0.0, totalPct);
        double const f = std::min(capPct / 100.0, std::max(0.0, 1.0 + (factor - 1.0) * strengthPct / 100.0));
        return int(stockPct * f + 0.5);
    }
}
