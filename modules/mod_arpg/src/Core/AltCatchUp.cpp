#include "AltCatchUp.h"

#include <algorithm>
#include <sstream>

namespace Arpg::Core
{
    std::vector<int> AltLevelOptions(int current, int accountMax, int step, int maxLevel)
    {
        std::vector<int> out;
        int const top = std::min(accountMax, maxLevel);
        if (step < 1)
            step = 1;
        for (int level = (current / step + 1) * step; level <= top; level += step)
            out.push_back(level);
        if (top > current && (out.empty() || out.back() != top))
            out.push_back(top);
        return out;
    }

    std::vector<uint32_t> TaxiMaskNodes(std::string const& mask)
    {
        std::vector<uint32_t> out;
        std::istringstream in(mask);
        unsigned long value = 0;
        uint32_t index = 0;
        while (in >> value)
        {
            for (uint32_t bit = 0; bit < 8; ++bit)
                if (value & (1ul << bit))
                    out.push_back(index * 8 + bit + 1);
            ++index;
        }
        return out;
    }
}
