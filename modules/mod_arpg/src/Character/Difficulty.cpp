#include "Character/Difficulty.h"
#include "Formulas.h"
#include "Dungeons/InstanceScaling.h"
#include "Monsters/Champions.h"
#include "Monsters/Superuniques.h"
#include "Loot/BossPity.h"
#include "Loot/PersonalLoot.h"
#include "Test/TestEvents.h"
#include "Creature.h"
#include "Random.h"
#include "Core/Difficulty.h"
#include "Paragon/Paragon.h"
#include "Scaling/WorldScaling.h"
#include "Dungeons/Rifts.h"

#include "ArpgConfig.h"
#include "DatabaseEnv.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "World.h"

#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    struct Stored
    {
        int difficulty = 0, champions = 0, tier = 0, dungeon = 0, superunique = 0;
    };

    std::mutex g_lock;
    std::unordered_map<uint32, Stored> g_cache;   // character guid -> stored settings
    // m39: 5-man instance id -> (map object, dungeon difficulty fixed at its first ask). The map pointer tells a recycled
    // instance id (reset dungeon) from the same instance.
    std::unordered_map<uint32, std::pair<Map const*, int>> g_instanceDiff;

    Stored Load(uint32 guid)
    {
        Stored s;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT difficulty, champions, tier, dungeon, superunique FROM character_arpg_difficulty WHERE guid = %u", guid))
        {
            Field* f = r->Fetch();
            s.difficulty = f[0].GetUInt8();
            s.champions = f[1].GetUInt8();
            s.tier = f[2].GetUInt8();
            s.dungeon = f[3].GetUInt8();
            s.superunique = f[4].GetUInt8();
        }
        return s;
    }

    Stored StoredOf(Player* p)
    {
        uint32 const guid = p->GetGUID().GetCounter();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_cache.find(guid);
            if (it != g_cache.end())
                return it->second;
        }
        Stored s = Load(guid);
        std::lock_guard<std::mutex> l(g_lock);
        g_cache[guid] = s;
        return s;
    }

    void Save(Player* p, Stored const& s)
    {
        uint32 const guid = p->GetGUID().GetCounter();
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_cache[guid] = s;
        }
        CharacterDatabase.PExecute("REPLACE INTO character_arpg_difficulty (guid, difficulty, champions, tier, dungeon, superunique) VALUES (%u, %u, %u, %u, %u, %u)",
            guid, uint32(s.difficulty), uint32(s.champions), uint32(s.tier), uint32(s.dungeon), uint32(s.superunique));
    }

    bool AtMaxLevel(Player* p)
    {
        return p->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    }

    class ArpgDifficultyPlayerScript : public PlayerScript
    {
    public:
        ArpgDifficultyPlayerScript() : PlayerScript("arpg_difficulty") { }

        void OnLogin(Player* player) override
        {
            if (!Arpg::Scaling::IsRealPlayer(player))
                return;
            Stored s = Load(player->GetGUID().GetCounter());
            std::lock_guard<std::mutex> l(g_lock);
            g_cache[player->GetGUID().GetCounter()] = s;
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_cache.erase(player->GetGUID().GetCounter());
        }

        // m39: the difficulty's extra items. Ordinary kills: a chance of one more magic item (green / blue from the Champion
        // table, boosted). 5-man dungeon bosses: a chance of one more blue item. Each player share rolls its own.
        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed || !Arpg::Scaling::IsRealPlayer(killer) || !sArpgConfig.Get().difficultyEnabled)
                return;
            if (Arpg::Monsters::BaseEntry(killed->GetEntry()) != killed->GetEntry() || Arpg::Monsters::WasChampionKill(killed) ||
                Arpg::Monsters::IsLiveSuperunique(killed->GetGUID().GetRawValue()) || killed->GetCreatureType() == CREATURE_TYPE_CRITTER)
                return;
            bool const boss = Arpg::Loot::IsBossEntry(killed->GetEntry());
            // Not gray, no totem, not a no-XP creature (IsHonorOrXPTarget minus its summoner rule: quest summons count).
            if (!boss && (killed->GetLevel() <= Trinity::XP::GetGrayLevel(killer->GetLevel()) || killed->IsTotem() ||
                (killed->GetCreatureTemplate()->flags_extra & CREATURE_FLAG_EXTRA_NO_XP_AT_KILL)))
                return;
            Give(killer, killed, boss, true);
            for (Player* m : Arpg::Loot::PersonalRecipients(killer, killed))
                Give(m, killed, boss, false);
        }

        static void Give(Player* p, Creature* killed, bool boss, bool isKiller)
        {
            Arpg::Settings const& s = sArpgConfig.Get();
            int const d = Arpg::Character::RewardDifficulty(p);
            if (d <= 0)
                return;
            Arpg::Core::RewardBonus const boost = Arpg::Character::RewardOf(p);
            uint32 item = 0;
            std::string quality;
            std::string kind;
            if (boss)
            {
                if (!Arpg::Character::IsFiveManDungeon(killed->GetMap()) || !roll_chance_f(float(d) * s.difficultyDungeonBossItemPct))
                    return;
                item = Arpg::Monsters::FloorItem(p, ITEM_QUALITY_RARE);
                quality = "blue";
                kind = "boss";
            }
            else
            {
                if (!roll_chance_f(boost.bonusItemPct))
                    return;
                item = Arpg::Monsters::DropTableItem(p, killed, s.championDrops, 0, quality, &boost);
                kind = "kill";
            }
            if (!item)
                return;
            if (isKiller)
            {
                Arpg::Monsters::AddLootItem(killed->loot, item);
                killed->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
            }
            else
                Arpg::Loot::AddPersonalItem(p, killed, item);
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "difficulty bonus item kind=" + kind + " difficulty=" +
                std::to_string(d) + " item=" + std::to_string(item) + " quality=" + quality);
        }
    };
}

namespace Arpg::Character
{
    void InstallDifficulty()
    {
        new ArpgDifficultyPlayerScript();
    }

    int TierCapOf(Player* player)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        if (!player || !s.difficultyEnabled || !AtMaxLevel(player))
            return 0;
        return Arpg::Core::TierCap(Arpg::Paragon::ParagonLevel(player), s.difficultyTierParagonStep, s.difficultyTierMax);
    }

    int StoredTier(Player* player)
    {
        return player ? StoredOf(player).tier : 0;
    }

    DifficultyPick DifficultyOf(Player* player)
    {
        DifficultyPick d;
        Arpg::Settings const& s = sArpgConfig.Get();
        if (!player || !s.difficultyEnabled || !Arpg::Scaling::IsRealPlayer(player))
            return d;
        Stored const st = StoredOf(player);
        d.difficulty = std::clamp(st.difficulty, 0, s.difficultyMaxLevel);
        d.champions = std::clamp(st.champions, 0, std::max(0, int(s.championModes.size()) - 1));
        d.tier = std::min(st.tier, TierCapOf(player));
        d.dungeon = std::clamp(st.dungeon, 0, s.difficultyDungeonMax);
        d.superunique = std::clamp(st.superunique, 0, Arpg::Core::SuHealthMaxStep(s.superuniqueHealth));
        return d;
    }

    bool IsFiveManDungeon(Map* map)
    {
        return map && map->Instanceable() && map->IsDungeon() && !map->IsRaid() && !map->IsBattlegroundOrArena();
    }

    int InstanceDifficulty(Map* map)
    {
        if (!IsFiveManDungeon(map) || !sArpgConfig.Get().difficultyEnabled)
            return 0;
        uint32 const id = map->GetInstanceId();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_instanceDiff.find(id);
            if (it != g_instanceDiff.end() && it->second.first == map)
                return it->second.second;
        }
        // First ask: fixed now from the real players inside (average); a rift instance keeps 0 (rifts have their own ladder).
        std::vector<int> diffs;
        Map::PlayerList const& players = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* p = itr->GetSource())
                if (!p->IsGameMaster() && Arpg::Scaling::IsRealPlayer(p))
                    diffs.push_back(DifficultyOf(p).dungeon);
        if (diffs.empty())
            return 0;   // nobody inside yet: decide when someone is
        int const d = Arpg::Dungeons::IsRiftInstance(map) ? 0 : Arpg::Core::AverageRounded(diffs);
        std::lock_guard<std::mutex> l(g_lock);
        if (g_instanceDiff.size() > 4096)
            g_instanceDiff.clear();
        g_instanceDiff[id] = { map, d };
        return d;
    }

    int RewardDifficulty(Player* player)
    {
        if (!player || !player->IsInWorld() || !Arpg::Scaling::IsRealPlayer(player))
            return 0;
        Map* map = player->GetMap();
        if (!map)
            return 0;
        if (!map->Instanceable())
            return DifficultyOf(player).difficulty;
        return InstanceDifficulty(map);
    }

    Arpg::Core::RewardBonus RewardOf(Player* player)
    {
        return Arpg::Core::DifficultyReward(sArpgConfig.Get().difficultyRewards, RewardDifficulty(player));
    }

    DifficultyGroup DifficultyNear(WorldObject* at, Player* anchor)
    {
        DifficultyGroup g;
        if (!at)
            return g;
        float const radius = sArpgConfig.Get().scaleRadius;
        std::vector<int> levels, diffs, modes, tiers, healths;
        auto add = [&](Player* p)
        {
            DifficultyPick const d = DifficultyOf(p);
            levels.push_back(int(p->GetLevel()));
            diffs.push_back(d.difficulty);
            modes.push_back(d.champions);
            tiers.push_back(d.tier);
            healths.push_back(d.superunique);
        };
        if (anchor)
            add(anchor);
        if (Map* map = at->GetMap())
        {
            Map::PlayerList const& players = map->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* p = itr->GetSource())
                    if (p != anchor && p->IsInWorld() && Arpg::Scaling::IsRealPlayer(p) && at->IsWithinDist(p, radius))
                        add(p);
        }
        g.players = int(levels.size());
        g.level = Arpg::Core::AverageRounded(levels);
        g.difficulty = Arpg::Core::AverageRounded(diffs);
        g.champions = Arpg::Core::AverageRounded(modes);
        g.tier = Arpg::Core::AverageRounded(tiers);
        g.superunique = Arpg::Core::AverageRounded(healths);
        return g;
    }

    bool SetDifficulty(Player* player, int difficulty, std::string& err)
    {
        int const max = sArpgConfig.Get().difficultyMaxLevel;
        if (difficulty < 0 || difficulty > max)
        {
            err = "difficulty must be 0-" + std::to_string(max);
            return false;
        }
        Stored s = StoredOf(player);
        s.difficulty = difficulty;
        Save(player, s);
        return true;
    }

    bool SetChampionMode(Player* player, int mode, std::string& err)
    {
        int const modes = int(sArpgConfig.Get().championModes.size());
        if (mode < 0 || mode >= modes)
        {
            err = "champions must be normal, fewer or duel";
            return false;
        }
        Stored s = StoredOf(player);
        s.champions = mode;
        Save(player, s);
        return true;
    }

    bool SetDungeonDifficulty(Player* player, int difficulty, std::string& err)
    {
        int const max = sArpgConfig.Get().difficultyDungeonMax;
        if (difficulty < 0 || difficulty > max)
        {
            err = "dungeon difficulty must be 0-" + std::to_string(max);
            return false;
        }
        Stored s = StoredOf(player);
        s.dungeon = difficulty;
        Save(player, s);
        return true;
    }

    bool SetSuperuniqueHealth(Player* player, int step, std::string& err)
    {
        int const max = Arpg::Core::SuHealthMaxStep(sArpgConfig.Get().superuniqueHealth);
        if (step < 0 || step > max)
        {
            err = "superunique health step must be 0-" + std::to_string(max);
            return false;
        }
        Stored s = StoredOf(player);
        s.superunique = step;
        Save(player, s);
        return true;
    }

    bool SetTier(Player* player, int tier, std::string& err)
    {
        int const cap = TierCapOf(player);
        if (tier < 0 || tier > cap)
        {
            err = "tier locked (max " + std::to_string(cap) + ")";
            return false;
        }
        Stored s = StoredOf(player);
        s.tier = tier;
        Save(player, s);
        return true;
    }

    std::string DescribeDifficulty(Player* player)
    {
        DifficultyPick const d = DifficultyOf(player);
        return "difficulty=" + std::to_string(d.difficulty) + " champions=" + Arpg::Core::ChampionModeName(d.champions) +
            " tier=" + std::to_string(d.tier) + " tier_cap=" + std::to_string(TierCapOf(player)) +
            " max=" + std::to_string(sArpgConfig.Get().difficultyMaxLevel) + " dungeon=" + std::to_string(d.dungeon) +
            " dungeon_max=" + std::to_string(sArpgConfig.Get().difficultyDungeonMax) +
            " dungeon_level=" + std::to_string(Arpg::Dungeons::ChosenLevel(player, 0)) +
            " superunique_health=" + std::to_string(100 + d.superunique * sArpgConfig.Get().superuniqueHealth.stepPct);
    }
}
