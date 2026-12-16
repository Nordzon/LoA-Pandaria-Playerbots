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

    // ---- m39-difficulty-rewards (owner 2026-12-17) ------------------------------------------------------------------
    // Reward bonuses. Per difficulty level d (open world slider, or the dungeon slider in a 5-man): magic find, gold find,
    // a bonus magic item chance on ordinary kills, drop quality (points moved from green to blue on the Champion /
    // Superunique tables) and Unique chance (% of the base). A Champion mode adds its own on Champion kills.
    struct RewardBonus
    {
        float magicFindPct = 0.0f;    // + % chance of a higher affix tier (added to the player's magic find)
        float goldFindPct = 0.0f;     // + % gold looted
        float bonusItemPct = 0.0f;    // % chance per ordinary kill of one more magic item
        float qualityShift = 0.0f;    // percentage points moved from green to blue
        float uniqueMult = 1.0f;      // x the Unique chance
    };
    // Per-level rates (Arpg.Difficulty.Reward*): mf, gold, bonus item, quality points, Unique %.
    struct RewardRates
    {
        float magicFindPct = 10.0f;
        float goldFindPct = 10.0f;
        float bonusItemPct = 1.0f;
        float qualityShift = 2.0f;
        float uniquePct = 10.0f;
    };
    RewardBonus DifficultyReward(RewardRates const& rates, int difficulty);
    // A Champion mode's own bonus, from "mf/gold/shift/uniquePct, ..." per mode (Arpg.Difficulty.ChampionModeRewards).
    std::vector<RewardBonus> ParseModeRewards(std::string const& text);
    RewardBonus ModeReward(std::vector<RewardBonus> const& modes, int mode);
    // Both together: additive %, quality points added, Unique multipliers multiplied.
    RewardBonus CombineRewards(RewardBonus const& a, RewardBonus const& b);

    // Drop rates (percent of 100) after a bonus: `shift` points move from green to blue (at most all of green), the
    // Unique chance x uniqueMult. Purple (epic) unchanged.
    void BoostRates(double& green, double& blue, double& unique, float shift, float uniqueMult);

    // Dungeon slider: a 5-man runs at (chosen level, or the players' level) + difficulty, never more than maxAbove over the
    // players' level (and never below the chosen level).
    int DungeonLevel(int chosenLevel, int playerLevel, int difficulty, int maxAbove);
    // Boss Unique ladder start with the dungeon slider: base + pointsPerLevel x difficulty (percent), at most 100.
    float UniqueLadderBase(float basePct, float pointsPerLevel, int difficulty);
}

#endif
