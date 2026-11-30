#include "Workbench.h"

#include <algorithm>

namespace Arpg::Core
{
    int WorkbenchBracket(int level)
    {
        return std::clamp(level / 10 * 10, 10, 90);
    }

    int WorkbenchSkill(int bracket)
    {
        static int const skill[] = { 1, 50, 125, 175, 225, 300, 350, 425, 525 };   // brackets 10 .. 90
        return skill[std::clamp(bracket / 10, 1, 9) - 1];
    }

    int WorkbenchMaterials(WorkbenchRules const& r, int quality, int bracket)
    {
        int const base = std::max(1, r.baseMaterials);
        switch (quality)
        {
            case 2: return base;
            case 3: return base * std::max(1, r.blueMult);
            case 4:
            {
                if (bracket < r.epicFromBracket)
                    return 0;
                // Steeper with every bracket: a straight line from the 60 multiplier to the 90 one (rounded).
                int const span = std::max(1, 90 - r.epicFromBracket);
                int const step = std::clamp(bracket - r.epicFromBracket, 0, span);
                int const mult = r.epicMultAt60 + ((r.epicMultAt90 - r.epicMultAt60) * step + span / 2) / span;
                return base * std::max(1, mult);
            }
            default: return 0;
        }
    }

    int WorkbenchCatalyst(int quality, int bracket)
    {
        if (quality == 3)
            return bracket <= 30 ? 1 : bracket <= 60 ? 2 : 3;
        return quality == 4 ? 3 : 0;
    }

    uint32_t WorkbenchCopper(WorkbenchRules const& r, int quality, int bracket)
    {
        uint32_t const mult = quality == 4 ? 10u : quality == 3 ? 3u : 1u;
        return r.copperPerLevel * uint32_t(std::max(0, bracket)) * mult;
    }
}
