#include "DropTable.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace Arpg::Core
{
    std::vector<DropPoint> ParseDropTable(std::string const& text)
    {
        std::vector<DropPoint> out;
        std::stringstream ss(text);
        std::string item;
        while (std::getline(ss, item, ','))
        {
            item.erase(std::remove_if(item.begin(), item.end(), [](char c) { return c == ' ' || c == '\t' || c == '"'; }), item.end());
            if (item.empty())
                continue;
            DropPoint p{};
            char colon = 0, s1 = 0, s2 = 0;
            std::stringstream is(item);
            if (!(is >> p.level >> colon >> p.green >> s1 >> p.blue >> s2 >> p.unique) || colon != ':' || s1 != '/' || s2 != '/' ||
                p.green < 0 || p.blue < 0 || p.unique < 0 || p.green + p.blue + p.unique > 100.0001)
                return {};
            out.push_back(p);
        }
        std::sort(out.begin(), out.end(), [](DropPoint const& a, DropPoint const& b) { return a.level < b.level; });
        return out;
    }

    DropPoint DropRatesAt(std::vector<DropPoint> const& t, int level)
    {
        if (t.empty())
            return DropPoint{ level, 0, 0, 0 };
        if (level <= t.front().level)
            return DropPoint{ level, t.front().green, t.front().blue, t.front().unique };
        if (level >= t.back().level)
            return DropPoint{ level, t.back().green, t.back().blue, t.back().unique };
        for (size_t i = 1; i < t.size(); ++i)
            if (level <= t[i].level)
            {
                DropPoint const& a = t[i - 1];
                DropPoint const& b = t[i];
                double const f = b.level == a.level ? 1.0 : double(level - a.level) / double(b.level - a.level);
                return DropPoint{ level, a.green + (b.green - a.green) * f, a.blue + (b.blue - a.blue) * f,
                                  a.unique + (b.unique - a.unique) * f };
            }
        return DropPoint{ level, t.back().green, t.back().blue, t.back().unique };
    }

    DropQuality RollDropQuality(DropPoint const& r, double u)
    {
        double const x = u * 100.0;
        if (x < r.unique)
            return DropQuality::Unique;
        if (x < r.unique + r.blue)
            return DropQuality::Blue;
        if (x < r.unique + r.blue + r.green)
            return DropQuality::Green;
        return DropQuality::None;
    }
}
