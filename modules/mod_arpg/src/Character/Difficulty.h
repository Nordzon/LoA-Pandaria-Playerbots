// m35-difficulty: each character's personal difficulty, Champion mode and monster tier (character_arpg_difficulty),
// and the averages over the real players near a monster (BALANCE §17). Rules in Core/Difficulty.
#ifndef ARPG_CHARACTER_DIFFICULTY_H
#define ARPG_CHARACTER_DIFFICULTY_H

#include "Define.h"
#include <string>

class Player;
class WorldObject;

namespace Arpg::Character
{
    struct DifficultyPick
    {
        int difficulty = 0;   // 0..Arpg.Difficulty.MaxLevel
        int champions = 0;    // 0 normal, 1 fewer, 2 duel
        int tier = 0;         // in effect: 0 below the max level, at most TierCap
    };

    // What the real players near `at` (within the scaling radius) play at; `anchor` (a real player) always counts.
    struct DifficultyGroup
    {
        int level = 0;        // average level
        int difficulty = 0;   // average difficulty
        int champions = 0;    // average Champion mode
        int tier = 0;         // average tier in effect
        int players = 0;
    };

    void InstallDifficulty();
    // The character's settings in effect (all 0 when Arpg.Difficulty.Enabled is 0).
    DifficultyPick DifficultyOf(Player* player);
    // The stored tier, before the cap / max-level rule.
    int StoredTier(Player* player);
    int TierCapOf(Player* player);
    DifficultyGroup DifficultyNear(WorldObject* at, Player* anchor);

    // Changes (saved at once). false + `err` when refused.
    bool SetDifficulty(Player* player, int difficulty, std::string& err);
    bool SetChampionMode(Player* player, int mode, std::string& err);
    bool SetTier(Player* player, int tier, std::string& err);
    // "difficulty=D champions=NAME tier=T tier_cap=C max=M" (commands, tests, companion).
    std::string DescribeDifficulty(Player* player);
}

#endif
