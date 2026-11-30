// Pure: Workbench rules (change m11-crafting, owner 2026-11-30: "a Blacksmith can gear themselves ... Blue bases that
// consume a fair amount of resources ... Epics on an ever steeper resource curve past level 60"). Unit-tested.
#ifndef ARPG_CORE_WORKBENCH_H
#define ARPG_CORE_WORKBENCH_H

#include <cstdint>

namespace Arpg::Core
{
    struct WorkbenchRules
    {
        int baseMaterials = 6;        // Arpg.Workbench.BaseMaterials (green)
        int blueMult = 3;             // Arpg.Workbench.BlueMult
        int epicMultAt60 = 8;         // Arpg.Workbench.EpicMultAt60 ... (straight line to)
        int epicMultAt90 = 15;        // Arpg.Workbench.EpicMultAt90
        int epicFromBracket = 60;     // Arpg.Workbench.EpicFromBracket
        uint32_t copperPerLevel = 500;   // Arpg.Workbench.CopperPerLevel (green: bracket x this; blue x3, epic x10)
    };

    // The character's 10-level bracket: 10 for levels 1-19, 20 for 20-29 ... 90 for 90.
    int WorkbenchBracket(int level);
    // Profession skill a bracket needs (10: 1, 20: 50 ... 90: 525).
    int WorkbenchSkill(int bracket);
    // Materials for a quality (2 green, 3 blue, 4 epic) at a bracket; 0 = that quality isn't craftable there.
    int WorkbenchMaterials(WorkbenchRules const& r, int quality, int bracket);
    // Catalyst band a quality needs (0 none, 1 Lesser, 2 Greater, 3 Grand).
    int WorkbenchCatalyst(int quality, int bracket);
    // Gold cost in copper.
    uint32_t WorkbenchCopper(WorkbenchRules const& r, int quality, int bracket);
}

#endif
