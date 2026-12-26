// m35-difficulty: each character's personal difficulty, Champion mode and monster tier (character_arpg_difficulty),
// and the averages over the real players near a monster (BALANCE §17). Rules in Core/Difficulty.
#ifndef ARPG_CHARACTER_DIFFICULTY_H
#define ARPG_CHARACTER_DIFFICULTY_H

#include "Define.h"
#include "Core/Difficulty.h"
#include <string>

class Player;
class WorldObject;
class Map;

namespace Arpg::Character
{
    struct DifficultyPick
    {
        int difficulty = 0;   // 0..Arpg.Difficulty.MaxLevel
        int champions = 0;    // 0 normal, 1 fewer, 2 duel
        int tier = 0;         // in effect: 0 below the max level, at most TierCap
        int dungeon = 0;      // m39: the dungeon slider, 0..Arpg.Difficulty.DungeonMaxLevel
        int superunique = 0;  // m57: Superunique health slider, steps above 100 %
    };

    // What the real players near `at` (within the scaling radius) play at; `anchor` (a real player) always counts.
    struct DifficultyGroup
    {
        int level = 0;        // average level
        int difficulty = 0;   // average difficulty
        int champions = 0;    // average Champion mode
        int tier = 0;         // average tier in effect
        int superunique = 0;  // average Superunique health step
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
    bool SetDungeonDifficulty(Player* player, int difficulty, std::string& err);
    bool SetSuperuniqueHealth(Player* player, int step, std::string& err);

    // m39-difficulty-rewards. A 5-man dungeon (not a raid) whose dungeon difficulty is fixed at its first ask from the real
    // players inside (average; 0 in a rift); 0 elsewhere.
    bool IsFiveManDungeon(Map* map);
    int InstanceDifficulty(Map* map);
    // The difficulty that sets this player's rewards where they stand: open world = their slider, 5-man = the instance's,
    // raids / battlegrounds = 0.
    int RewardDifficulty(Player* player);
    Arpg::Core::RewardBonus RewardOf(Player* player);
    // "difficulty=D champions=NAME tier=T tier_cap=C max=M" (commands, tests, companion).
    std::string DescribeDifficulty(Player* player);
}

#endif
