// m70-quest-essence: which hand-ins pay Salvaged Essence. No game headers.
#ifndef ARPG_CORE_QUESTESSENCE_H
#define ARPG_CORE_QUESTESSENCE_H

#include <algorithm>
#include <cstdint>
#include <vector>

namespace Arpg::Core
{
    // Ordinary quests end after one hand-in and dailies / weeklies / monthlies have their own reset: they always pay. Everything
    // else that can be handed in again pays once until the daily reset (paidUntil = the reset stored at the last paid one, 0 = none).
    inline bool QuestLimitedPerDay(bool repeatable, bool periodic) { return repeatable && !periodic; }
    inline bool QuestPaysEssence(bool repeatable, bool periodic, int64_t paidUntil, int64_t now)
    {
        return !QuestLimitedPerDay(repeatable, periodic) || paidUntil <= now;
    }

    // `total` split into stacks no bigger than the item allows.
    inline std::vector<uint32_t> EssenceStacks(uint32_t total, uint32_t stack)
    {
        std::vector<uint32_t> out;
        stack = std::max<uint32_t>(1, stack);
        for (; total; total -= out.back())
            out.push_back(std::min(total, stack));
        return out;
    }
}

#endif
