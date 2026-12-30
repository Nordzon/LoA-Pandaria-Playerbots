// Champion / Superunique drop tables by level (change m12-drop-tables, owner 2026-11-30): one item per kill whose quality is
// green / blue / Unique with rates set at a few levels and interpolated linearly in between (fractional rates allowed),
// no bad-luck counter. Text form (arpg.conf): "1:90/9/1, 50:80/15/5, 90:70/20/10" = level:green/blue/unique in percent,
// optional 4th column = epic (m33, owner 2026-12-13: Superunique rolls "1:90/9/0/1, ..." = green/blue/-/purple).
#ifndef ARPG_CORE_DROPTABLE_H
#define ARPG_CORE_DROPTABLE_H

#include <string>
#include <vector>

namespace Arpg::Core
{
    struct DropPoint { int level; double green, blue, unique; double epic = 0.0; };
    enum class DropQuality { None = 0, Green = 2, Blue = 3, Epic = 4, Unique = 5 };

    // Parses the text form; points sorted by level. Empty on a malformed string.
    std::vector<DropPoint> ParseDropTable(std::string const& text);
    // Rates at a level (clamped to the first / last point, linear in between). An empty table gives all zeros.
    DropPoint DropRatesAt(std::vector<DropPoint> const& table, int level);
    // u in [0, 1): which quality the roll gives, bands in the order unique, epic, blue, green (percentages are of 100;
    // anything past their sum = None).
    DropQuality RollDropQuality(DropPoint const& rates, double u);
    // m77 jackpot: chancePct % of the kills, split by the weights (80 / 17 / 3), as rates of 100 for RollDropQuality.
    DropPoint JackpotRates(double chancePct, double blue, double epic, double unique);
}

#endif
