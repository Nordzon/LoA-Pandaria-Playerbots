// Personal difficulty (change m35-difficulty, owner 2026-12-16; numbers docs/BALANCE.md §17). Pure logic, unit-tested.
// Each character picks a difficulty (levels added to the monsters near them), a Champion mode and, at the max level, a
// monster tier. Several real players near a monster: the average of each value.
#ifndef ARPG_CORE_DIFFICULTY_H
#define ARPG_CORE_DIFFICULTY_H

#include <cstdint>
#include <string>
#include <vector>

namespace Arpg::Core
{
    // Rounded average (0.5 up); empty -> 0.
    int AverageRounded(std::vector<int> const& values);

    // Highest tier a max-level character may pick: one per `paragonStep` Paragon levels, at most `tierMax`.
    int TierCap(int paragonLevel, int paragonStep, int tierMax);
    // 1 + pct% x tier (tier <= 0 -> 1).
    float TierMult(int tier, float pctPerTier);

    // XP factor for a kill by a player with this difficulty (m35): 1 when difficulty <= 0 or the monster is not above the
    // player; else the core's level bonus ((20 + min(diff, 4)) / 20) is replaced by the monster's base-health ratio (at
    // least 1), then x (1 + premiumPct% x difficulty).
    float DifficultyXpMult(float healthRatio, int levelDiff, int difficulty, float premiumPct);

    // One Champion mode (normal / fewer / duel), all multipliers on top of the level band.
    struct ChampionModeDef
    {
        float campSize = 100.0f;   // camp square size (yards)
        int minionsMin = -1;       // -1 = the band's
        int minionsMax = -1;
        float healthMult = 1.0f;
        float damageMult = 1.0f;
        int affixBonus = 0;        // added to the band's affix min / max
        float xpMult = 1.0f;       // on top of Arpg.Champion.XpMult
        int itemsMin = 1;          // items per player share
        int itemsMax = 1;
    };
    // "campSize:minMin:minMax:health:damage:affixBonus:xp:itemsMin:itemsMax, ..." (one entry per mode, in mode order).
    // Bad entries are skipped; items are clamped to [1, 2] (owner: at most 2). Empty result -> one default (normal) mode.
    std::vector<ChampionModeDef> ParseChampionModes(std::string const& text);
    // Mode `mode` of the list, clamped to its range.
    ChampionModeDef const& ChampionMode(std::vector<ChampionModeDef> const& modes, int mode);

    // Names: 0 normal, 1 fewer, 2 duel; -1 for an unknown name.
    int ChampionModeFromName(std::string const& name);
    char const* ChampionModeName(int mode);
}

#endif
