// Workbench brackets, catalyst/essence costs, skill-up colours (change m11c-workbench-brackets).
#include "TestHarness.h"
#include "Workbench.h"

using namespace Arpg::Core;

TEST(workbench_catalysts_and_essence_scale)
{
    WorkbenchRules r;
    CHECK_EQ(WorkbenchCatalystCount(r, 2), 0);
    CHECK_EQ(WorkbenchCatalystCount(r, 3), 3);     // owner: 3 per blue
    CHECK_EQ(WorkbenchCatalystCount(r, 4), 5);     // owner: 5 per epic
    CHECK_EQ(WorkbenchEssence(r, 3, 20), 10);      // at least 5: 10 at bracket 20
    CHECK_EQ(WorkbenchEssence(r, 3, 10), 5);
    CHECK_EQ(WorkbenchEssence(r, 3, 90), 45);
    CHECK_EQ(WorkbenchEssence(r, 4, 60), 90);
    CHECK_EQ(WorkbenchEssence(r, 2, 50), 0);
}

TEST(workbench_any_bracket)
{
    CHECK_EQ(WorkbenchPickBracket(0, 34), 30);     // default: own bracket
    CHECK_EQ(WorkbenchPickBracket(60, 34), 60);    // above your level is allowed
    CHECK_EQ(WorkbenchPickBracket(10, 90), 10);
    CHECK_EQ(WorkbenchPickBracket(95, 34), 30);    // out of range -> own
}

TEST(workbench_skill_colours_cover_every_skill)
{
    CHECK_EQ(WorkbenchSkillColour(40, 20), 0);     // below the need (50)
    CHECK_EQ(WorkbenchSkillColour(50, 20), 4);     // bracket 20: need 50, next 125, span 75
    CHECK_EQ(WorkbenchSkillColour(75, 20), 3);
    CHECK_EQ(WorkbenchSkillColour(100, 20), 2);
    CHECK_EQ(WorkbenchSkillColour(149, 20), 2);    // green until next need + 25
    CHECK_EQ(WorkbenchSkillColour(150, 20), 1);
    CHECK_EQ(WorkbenchSkillColour(599, 90), 2);
    CHECK_EQ(WorkbenchSkillColour(600, 90), 1);
    // No skill from 1 to 599 is grey in every bracket it can craft.
    for (int s = 1; s < 600; ++s)
    {
        bool gains = false;
        for (int b = 10; b <= 90; b += 10)
            gains = gains || WorkbenchSkillColour(s, b) >= 2;
        CHECK(gains);
    }
}
