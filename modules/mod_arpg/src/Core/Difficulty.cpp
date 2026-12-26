#include "Difficulty.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace Arpg::Core
{
    int AverageRounded(std::vector<int> const& values)
    {
        if (values.empty())
            return 0;
        long long sum = 0;
        for (int v : values)
            sum += v;
        return int(std::floor(double(sum) / double(values.size()) + 0.5));
    }

    int TierCap(int paragonLevel, int paragonStep, int tierMax)
    {
        if (paragonStep <= 0 || paragonLevel <= 0 || tierMax <= 0)
            return 0;
        return std::min(tierMax, paragonLevel / paragonStep);
    }

    float TierMult(int tier, float pctPerTier)
    {
        if (tier <= 0 || pctPerTier <= 0.0f)
            return 1.0f;
        return 1.0f + pctPerTier / 100.0f * float(tier);
    }

    float DifficultyXpMult(float healthRatio, int levelDiff, int difficulty, float premiumPct)
    {
        if (difficulty <= 0 || levelDiff <= 0)
            return 1.0f;
        float const core = float(20 + std::min(levelDiff, 4)) / 20.0f;
        float const ratio = std::max(1.0f, healthRatio);
        return ratio / core * (1.0f + std::max(0.0f, premiumPct) / 100.0f * float(difficulty));
    }

    std::vector<ChampionModeDef> ParseChampionModes(std::string const& text)
    {
        std::vector<ChampionModeDef> out;
        std::stringstream entries(text);
        std::string entry;
        while (std::getline(entries, entry, ','))
        {
            std::vector<std::string> f;
            std::stringstream parts(entry);
            std::string part;
            while (std::getline(parts, part, ':'))
                f.push_back(part);
            if (f.size() != 9)
                continue;
            ChampionModeDef m;
            m.campSize = float(std::atof(f[0].c_str()));
            m.minionsMin = std::atoi(f[1].c_str());
            m.minionsMax = std::atoi(f[2].c_str());
            m.healthMult = float(std::atof(f[3].c_str()));
            m.damageMult = float(std::atof(f[4].c_str()));
            m.affixBonus = std::max(0, std::atoi(f[5].c_str()));
            m.xpMult = float(std::atof(f[6].c_str()));
            m.itemsMin = std::clamp(std::atoi(f[7].c_str()), 1, 2);
            m.itemsMax = std::clamp(std::atoi(f[8].c_str()), m.itemsMin, 2);
            if (!(m.campSize > 1.0f) || !(m.healthMult > 0.0f) || !(m.damageMult > 0.0f) || !(m.xpMult > 0.0f))
                continue;
            if (m.minionsMin < 0 || m.minionsMax < 0)
                m.minionsMin = m.minionsMax = -1;
            else if (m.minionsMax < m.minionsMin)
                m.minionsMax = m.minionsMin;
            out.push_back(m);
        }
        if (out.empty())
            out.push_back(ChampionModeDef());
        return out;
    }

    ChampionModeDef const& ChampionMode(std::vector<ChampionModeDef> const& modes, int mode)
    {
        static ChampionModeDef const fallback;
        if (modes.empty())
            return fallback;
        return modes[size_t(std::clamp(mode, 0, int(modes.size()) - 1))];
    }

    int ChampionModeFromName(std::string const& name)
    {
        if (name == "normal" || name == "0") return 0;
        if (name == "fewer" || name == "1") return 1;
        if (name == "duel" || name == "2") return 2;
        return -1;
    }

    char const* ChampionModeName(int mode)
    {
        switch (mode)
        {
            case 1: return "fewer";
            case 2: return "duel";
            default: return "normal";
        }
    }

    RewardBonus DifficultyReward(RewardRates const& rates, int difficulty)
    {
        RewardBonus b;
        if (difficulty <= 0)
            return b;
        float const d = float(difficulty);
        b.magicFindPct = rates.magicFindPct * d;
        b.goldFindPct = rates.goldFindPct * d;
        b.bonusItemPct = rates.bonusItemPct * d;
        b.qualityShift = rates.qualityShift * d;
        b.uniqueMult = 1.0f + rates.uniquePct * d / 100.0f;
        return b;
    }

    std::vector<RewardBonus> ParseModeRewards(std::string const& text)
    {
        std::vector<RewardBonus> out;
        std::stringstream ss(text);
        std::string entry;
        while (std::getline(ss, entry, ','))
        {
            float v[4] = { 0, 0, 0, 0 };
            int n = 0;
            std::stringstream es(entry);
            std::string part;
            bool ok = true;
            while (std::getline(es, part, '/') && n < 4)
            {
                char* end = nullptr;
                v[n] = std::strtof(part.c_str(), &end);
                if (end == part.c_str()) { ok = false; break; }
                ++n;
            }
            if (!ok || n != 4)
                continue;
            RewardBonus b;
            b.magicFindPct = std::max(0.0f, v[0]);
            b.goldFindPct = std::max(0.0f, v[1]);
            b.qualityShift = std::max(0.0f, v[2]);
            b.uniqueMult = 1.0f + std::max(0.0f, v[3]) / 100.0f;
            out.push_back(b);
        }
        return out;
    }

    RewardBonus ModeReward(std::vector<RewardBonus> const& modes, int mode)
    {
        if (modes.empty() || mode < 0 || mode >= int(modes.size()))
            return RewardBonus();
        return modes[size_t(mode)];
    }

    RewardBonus CombineRewards(RewardBonus const& a, RewardBonus const& b)
    {
        RewardBonus r;
        r.magicFindPct = a.magicFindPct + b.magicFindPct;
        r.goldFindPct = a.goldFindPct + b.goldFindPct;
        r.bonusItemPct = a.bonusItemPct + b.bonusItemPct;
        r.qualityShift = a.qualityShift + b.qualityShift;
        r.uniqueMult = a.uniqueMult * b.uniqueMult;
        return r;
    }

    void BoostRates(double& green, double& blue, double& unique, float shift, float uniqueMult)
    {
        double const moved = std::clamp(double(shift), 0.0, std::max(0.0, green));
        green -= moved;
        blue += moved;
        unique *= std::max(0.0, double(uniqueMult));
    }

    int DungeonLevel(int chosenLevel, int playerLevel, int difficulty, int maxAbove)
    {
        int const base = chosenLevel > 0 ? chosenLevel : playerLevel;
        if (difficulty <= 0)
            return base;
        return std::max(base, std::min(base + difficulty, playerLevel + std::max(0, maxAbove)));
    }

    int SuHealthMaxStep(SuHealthRates const& r)
    {
        return r.stepPct > 0 && r.maxPct > 100 ? (r.maxPct - 100) / r.stepPct : 0;
    }

    SuHealthBonus SuHealthOf(SuHealthRates const& r, int step)
    {
        SuHealthBonus b;
        float const n = float(std::clamp(step, 0, SuHealthMaxStep(r)));
        b.healthMult = 1.0f + n * float(r.stepPct) / 100.0f;
        b.xpMult = 1.0f + n * r.xpPct / 100.0f;
        b.itemPct = n * r.itemPct;
        b.qualityShift = n * r.qualityShift;
        b.uniqueMult = 1.0f + n * r.uniquePct / 100.0f;
        b.essenceMult = 1.0f + n * r.essencePct / 100.0f;
        return b;
    }

    int ExtraItems(float itemPct, float roll)
    {
        if (itemPct <= 0.0f)
            return 0;
        int const full = int(itemPct / 100.0f);
        return full + (roll < itemPct - 100.0f * float(full) ? 1 : 0);
    }

    float UniqueLadderBase(float basePct, float pointsPerLevel, int difficulty)
    {
        return std::min(100.0f, basePct + pointsPerLevel * float(std::max(0, difficulty)));
    }
}
