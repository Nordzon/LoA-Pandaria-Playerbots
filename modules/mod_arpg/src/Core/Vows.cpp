#include "Vows.h"

namespace Arpg::Core
{
    int VowSlotsAt(int level, int minLevel, int secondLevel)
    {
        if (level < minLevel)
            return 0;
        if (secondLevel > 0 && level >= secondLevel)
            return 2;
        return 1;
    }

    uint32_t VowSwitchWait(uint64_t now, uint64_t lastSwitch, uint32_t cooldown)
    {
        if (!lastSwitch || now >= lastSwitch + cooldown)
            return 0;
        return uint32_t(lastSwitch + cooldown - now);
    }

    std::map<uint32_t, int32_t> SumVowAuras(std::vector<std::pair<uint32_t, int32_t>> const& parts)
    {
        std::map<uint32_t, int32_t> out;
        for (auto const& p : parts)
            if (p.first)
                out[p.first] += p.second;
        for (auto it = out.begin(); it != out.end();)
            it = it->second == 0 ? out.erase(it) : std::next(it);
        return out;
    }

    uint32_t ScaleExternalHeal(uint32_t heal, int32_t pct)
    {
        int64_t v = int64_t(heal) * (100 + int64_t(pct)) / 100;
        return v < 0 ? 0u : uint32_t(v);
    }
}
