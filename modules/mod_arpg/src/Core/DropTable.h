// Champion / Superunique drop tables by level (change m12-drop-tables, owner 2026-11-30): one item per kill whose quality is
// green / blue / Unique with rates set at a few levels and interpolated linearly in between (fractional rates allowed),
// no bad-luck counter. Text form (arpg.conf): "1:90/9/1, 50:80/15/5, 90:70/20/10" = level:green/blue/unique in percent.
#ifndef ARPG_CORE_DROPTABLE_H
#define ARPG_CORE_DROPTABLE_H

#include <string>
#include <vector>

namespace Arpg::Core
{
    struct DropPoint { int level; double green, blue, unique; };
    enum class DropQuality { None = 0, Green = 2, Blue = 3, Unique = 5 };

    // Parses the text form; points sorted by level. Empty on a malformed string.
    std::vector<DropPoint> ParseDropTable(std::string const& text);
    // Rates at a level (clamped to the first / last point, linear in between). An empty table gives all zeros.
    DropPoint DropRatesAt(std::vector<DropPoint> const& table, int level);
    // u in [0, 1): which quality the roll gives (percentages are of 100; anything past their sum = None).
    DropQuality RollDropQuality(DropPoint const& rates, double u);
}

#endif
