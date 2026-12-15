#include "WarlockTank.h"

#include <algorithm>
#include <cmath>

namespace Arpg::Core
{
    float VengeanceSpAfterHit(float oldAmount, uint32_t remainingMs, uint32_t fullMs, uint32_t damage, bool spellHit,
                              float attackerSwingMs, float realmMultiplier, int pct, uint32_t maxHealth)
    {
        if (pct <= 0)
            return 0.0f;
        double left = 0.0;
        if (fullMs > 0 && oldAmount > 0.0f)
            left = double(oldAmount) * std::min<double>(remainingMs, fullMs) / double(fullMs);
        double const scale = std::max(0.0, double(realmMultiplier)) * pct / 100.0;
        double const gain = double(damage) * 0.015 * (spellHit ? 2.5 : 1.0) * scale;
        double const perSecond = spellHit ? 1.0 / 60.0 : (attackerSwingMs > 0.0f ? 1000.0 / double(attackerSwingMs) : 0.5);
        double const floor = double(damage) * 0.015 * perSecond * 20.0 * 0.66 * scale;
        double const cap = double(maxHealth) * pct / 100.0;
        return float(std::min(std::max(left + gain, floor), cap));
    }

    int32_t FuryFromHit(uint32_t damage, uint32_t maxHealth, float perPct)
    {
        if (!maxHealth || perPct <= 0.0f)
            return 0;
        return int32_t(std::floor(double(damage) * 100.0 / double(maxHealth) * double(perPct)));
    }

    uint32_t SlashHeal(uint32_t damage, int pct)
    {
        if (pct <= 0)
            return 0;
        return uint32_t(uint64_t(damage) * uint64_t(pct) / 100u);
    }

    void AddSiphonStack(std::vector<SiphonStack>& stacks, SiphonStack const& add, size_t maxStacks)
    {
        if (maxStacks == 0)
            return;
        if (stacks.size() < maxStacks)
        {
            stacks.push_back(add);
            return;
        }
        auto oldest = std::min_element(stacks.begin(), stacks.end(),
            [](SiphonStack const& a, SiphonStack const& b) { return a.order < b.order; });
        *oldest = add;
    }

    void SplitSiphon(uint32_t damage, int upfrontPct, int ticks, uint32_t& upfront, uint32_t& perTick)
    {
        int const pct = std::clamp(upfrontPct, 0, 100);
        upfront = uint32_t(uint64_t(damage) * uint64_t(pct) / 100u);
        uint32_t const rest = damage - upfront;
        perTick = ticks > 0 ? rest / uint32_t(ticks) : 0;
        if (rest > 0 && ticks > 0 && perTick == 0)
            perTick = 1;
    }

    float SiphonTargetMult(int targets, float singleMult)
    {
        return targets == 1 ? std::max(1.0f, singleMult) : 1.0f;
    }
}
