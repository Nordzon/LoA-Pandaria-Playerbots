// Champion / Superunique drop tables (change m12-drop-tables).
#include "TestHarness.h"
#include "DropTable.h"

#include <cmath>

using namespace Arpg::Core;

static bool Near(double a, double b) { return std::fabs(a - b) < 1e-9; }

TEST(droptable_parse_and_owner_points)
{
    auto su = ParseDropTable("1:90/9/1, 50:80/15/5, 90:70/20/10");
    CHECK_EQ(su.size(), size_t(3));
    DropPoint p = DropRatesAt(su, 50);
    CHECK(Near(p.green, 80) && Near(p.blue, 15) && Near(p.unique, 5));
    p = DropRatesAt(su, 1);
    CHECK(Near(p.green, 90) && Near(p.blue, 9) && Near(p.unique, 1));
    p = DropRatesAt(su, 90);
    CHECK(Near(p.unique, 10));
    // clamped outside the points
    CHECK(Near(DropRatesAt(su, 100).unique, 10));
    CHECK(Near(DropRatesAt(su, 0).unique, 1));
    // unordered input is sorted
    CHECK_EQ(ParseDropTable("90:80/15/5, 1:95/5/0").front().level, 1);
}

TEST(droptable_interpolates_fractional_rates)
{
    auto su = ParseDropTable("1:90/9/1, 50:80/15/5, 90:70/20/10");
    DropPoint p = DropRatesAt(su, 70);   // halfway 50..90
    CHECK(Near(p.green, 75) && Near(p.blue, 17.5) && Near(p.unique, 7.5));
    p = DropRatesAt(su, 25);             // 24/49 of 1..50
    CHECK(Near(p.unique, 1 + 4.0 * 24 / 49));
    auto ch = ParseDropTable("1:95/5/0, 50:90/9/1, 90:80/15/5");
    CHECK(Near(DropRatesAt(ch, 1).unique, 0));
    CHECK(Near(DropRatesAt(ch, 70).unique, 3));
}

TEST(droptable_rejects_bad_text)
{
    CHECK(ParseDropTable("1:90/9").empty());
    CHECK(ParseDropTable("1-90/9/1").empty());
    CHECK(ParseDropTable("1:90/20/1").empty());   // > 100%
    CHECK(DropRatesAt({}, 40).green == 0);
}

TEST(droptable_roll_bands)
{
    DropPoint r{ 1, 90, 9, 1 };
    CHECK(RollDropQuality(r, 0.0) == DropQuality::Unique);
    CHECK(RollDropQuality(r, 0.0099) == DropQuality::Unique);
    CHECK(RollDropQuality(r, 0.01) == DropQuality::Blue);
    CHECK(RollDropQuality(r, 0.0999) == DropQuality::Blue);
    CHECK(RollDropQuality(r, 0.10) == DropQuality::Green);
    CHECK(RollDropQuality(r, 0.9999) == DropQuality::Green);
    DropPoint partial{ 1, 50, 0, 0 };
    CHECK(RollDropQuality(partial, 0.75) == DropQuality::None);
}

TEST(droptable_epic_column)                               // m33: Superunique rolls green / blue / purple + a Unique roll
{
    auto su = ParseDropTable("1:90/9/0/1, 50:82/15/0/3, 90:75/20/0/5");
    CHECK_EQ(su.size(), size_t(3));
    DropPoint p = DropRatesAt(su, 70);
    CHECK(Near(p.green, 78.5) && Near(p.blue, 17.5) && Near(p.epic, 4) && Near(p.unique, 0));
    CHECK(Near(DropRatesAt(su, 1).epic, 1) && Near(DropRatesAt(su, 90).epic, 5));
    auto un = ParseDropTable("1:0/0/1, 50:0/0/5, 90:0/0/10");
    CHECK(Near(DropRatesAt(un, 70).unique, 7.5));
    DropPoint r = DropRatesAt(su, 1);
    CHECK(RollDropQuality(r, 0.0) == DropQuality::Epic);
    CHECK(RollDropQuality(r, 0.0099) == DropQuality::Epic);
    CHECK(RollDropQuality(r, 0.01) == DropQuality::Blue);
    CHECK(RollDropQuality(r, 0.10) == DropQuality::Green);
    CHECK(RollDropQuality(r, 0.9999) == DropQuality::Green);
    CHECK(ParseDropTable("1:90/9/0/1/5").empty());   // five columns
    CHECK(ParseDropTable("1:90/9/0/2").empty());     // > 100%
    CHECK(Near(ParseDropTable("1:90/9/1").front().epic, 0));   // 3 columns: no epic
}

TEST(droptable_catalyst_spread)                          // m33: Superunique catalyst tier by level (lesser/greater/grand)
{
    auto c = ParseDropTable("1:100/0/0, 30:60/40/0, 60:20/50/30, 90:0/40/60");
    DropPoint p = DropRatesAt(c, 45);
    CHECK(Near(p.green, 40) && Near(p.blue, 45) && Near(p.unique, 15));
    CHECK(RollDropQuality(DropRatesAt(c, 1), 0.5) == DropQuality::Green);
    CHECK(RollDropQuality(DropRatesAt(c, 90), 0.0) == DropQuality::Unique);
}

TEST(jackpot_rates)                                   // m77
{
    DropPoint const r = JackpotRates(1.0, 80, 17, 3);
    CHECK_NEAR(r.blue, 0.8, 1e-9);
    CHECK_NEAR(r.epic, 0.17, 1e-9);
    CHECK_NEAR(r.unique, 0.03, 1e-9);
    CHECK(RollDropQuality(r, 0.0) == DropQuality::Unique);
    CHECK(RollDropQuality(r, 0.0015) == DropQuality::Epic);
    CHECK(RollDropQuality(r, 0.005) == DropQuality::Blue);
    CHECK(RollDropQuality(r, 0.0101) == DropQuality::None);
    CHECK(RollDropQuality(JackpotRates(0, 80, 17, 3), 0.0) == DropQuality::None);
    CHECK(RollDropQuality(JackpotRates(5, 0, 0, 0), 0.0) == DropQuality::None);
    CHECK(RollDropQuality(JackpotRates(500, 1, 0, 0), 0.9999) == DropQuality::Blue);
}
