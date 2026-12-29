// Optional breadcrumbs (quest pass 27, owner 2026-12-12).
#include "TestHarness.h"
#include "Breadcrumbs.h"

#include <map>
#include <set>

using namespace Arpg::Core;

namespace
{
    struct World
    {
        std::map<uint32_t, QuestLinks> q;
        std::set<uint32_t> doneSet;
        bool Run(uint32_t id, std::vector<uint32_t>& credit)
        {
            return PrereqsSkippable(id,
                [this](uint32_t x) -> QuestLinks const* { auto it = q.find(x); return it == q.end() ? nullptr : &it->second; },
                [this](uint32_t x) { return doneSet.count(x) > 0; }, credit);
        }
    };
}

TEST(breadcrumb_facts)
{
    BreadcrumbFacts f;
    f.hasEnder = true;
    CHECK(IsBreadcrumb(f));
    BreadcrumbFacts k = f; k.objectives = 1;      CHECK(!IsBreadcrumb(k));   // real work
    BreadcrumbFacts v = f; v.event = true;        CHECK(!IsBreadcrumb(v));   // a flight, an escort (Survey the Land 9991)
    BreadcrumbFacts i = f; i.rewardItems = 1;     CHECK(!IsBreadcrumb(i));   // an item that may be needed later
    BreadcrumbFacts s = f; s.rewardSpell = 5;     CHECK(!IsBreadcrumb(s));   // teaches / casts something
    BreadcrumbFacts r = f; r.repeatable = true;   CHECK(!IsBreadcrumb(r));
    BreadcrumbFacts e = f; e.exclusiveGroup = 3;  CHECK(!IsBreadcrumb(e));   // alternatives can be a real choice
    BreadcrumbFacts n = f; n.hasEnder = false;    CHECK(!IsBreadcrumb(n));
}

TEST(breadcrumb_fuselight_chain_credited_oldest_first)
{
    // 27762 Fuselight, Ho! -> 27763 To Fuselight Proper -> 27774 Easily Swayed (real work)
    World w;
    w.q[27762] = { true, 0, {} };
    w.q[27763] = { true, 27762, {} };
    w.q[27774] = { false, 27763, {} };
    std::vector<uint32_t> c;
    CHECK(w.Run(27774, c));
    CHECK_EQ(int(c.size()), 2);
    CHECK_EQ(int(c[0]), 27762);
    CHECK_EQ(int(c[1]), 27763);

    w.doneSet.insert(27763);                       // done the way the game meant: nothing to credit
    CHECK(w.Run(27774, c));
    CHECK(c.empty());
}

TEST(breadcrumb_real_work_still_gates)
{
    // 27775 (kill quest) -> 27776: not skippable
    World w;
    w.q[27775] = { false, 0, {} };
    w.q[27776] = { false, 27775, {} };
    std::vector<uint32_t> c;
    CHECK(!w.Run(27776, c));
    CHECK(c.empty());

    // kill quest K -> talk step T -> Q: T is a breadcrumb but its own prerequisite (K) is not done -> Q stays gated
    w.q[1] = { false, 0, {} };
    w.q[2] = { true, 1, {} };
    w.q[3] = { false, 2, {} };
    CHECK(!w.Run(3, c));
    w.doneSet.insert(1);
    CHECK(w.Run(3, c));
    CHECK_EQ(int(c.size()), 1);
    CHECK_EQ(int(c[0]), 2);
}

TEST(breadcrumb_dependents_and_negative_prev)
{
    World w;
    w.q[10] = { false, 0, {} };                    // real alternative
    w.q[11] = { true, 0, {} };                     // breadcrumb alternative
    w.q[12] = { false, 0, { 10, 11 } };
    std::vector<uint32_t> c;
    CHECK(w.Run(12, c));
    CHECK_EQ(int(c.size()), 1);
    CHECK_EQ(int(c[0]), 11);
    w.doneSet.insert(10);                          // one alternative done: nothing to credit
    CHECK(w.Run(12, c));
    CHECK(c.empty());

    w.q[20] = { true, 0, {} };
    w.q[21] = { false, -20, {} };                  // "must have taken 20": left alone
    CHECK(!w.Run(21, c));
}

TEST(breadcrumb_depth_limit)
{
    World w;
    for (uint32_t i = 1; i <= 10; ++i)
        w.q[i] = { true, int32_t(i - 1), {} };
    w.q[11] = { false, 10, {} };
    std::vector<uint32_t> c;
    CHECK(!w.Run(11, c));                          // 10 breadcrumbs in a row: beyond the default depth (6)
}
