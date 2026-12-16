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
}
