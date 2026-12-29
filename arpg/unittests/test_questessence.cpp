#include "TestHarness.h"

#include "QuestEssence.h"

using namespace Arpg::Core;

TEST(questessence_only_free_repeatables_wait_for_the_reset)
{
    CHECK(QuestPaysEssence(false, false, 0, 1000));
    CHECK(QuestPaysEssence(true, true, 5000, 1000));      // a daily keeps its own limit
    CHECK(QuestPaysEssence(true, false, 0, 1000));
    CHECK(!QuestPaysEssence(true, false, 5000, 1000));
    CHECK(QuestPaysEssence(true, false, 5000, 5000));     // the reset has come
}

TEST(questessence_back_pay_splits_into_full_stacks)
{
    CHECK(EssenceStacks(0, 999).empty());
    CHECK(EssenceStacks(10, 999) == std::vector<uint32_t>{ 10 });
    CHECK(EssenceStacks(3190, 999) == (std::vector<uint32_t>{ 999, 999, 999, 193 }));
}
