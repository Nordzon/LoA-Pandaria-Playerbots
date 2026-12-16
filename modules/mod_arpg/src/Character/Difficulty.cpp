#include "Character/Difficulty.h"
#include "Core/Difficulty.h"
#include "Paragon/Paragon.h"
#include "Scaling/WorldScaling.h"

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
        int difficulty = 0, champions = 0, tier = 0;
    };

    std::mutex g_lock;
    std::unordered_map<uint32, Stored> g_cache;   // character guid -> stored settings

    Stored Load(uint32 guid)
    {
        Stored s;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT difficulty, champions, tier FROM character_arpg_difficulty WHERE guid = %u", guid))
        {
            Field* f = r->Fetch();
            s.difficulty = f[0].GetUInt8();
            s.champions = f[1].GetUInt8();
            s.tier = f[2].GetUInt8();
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
        CharacterDatabase.PExecute("REPLACE INTO character_arpg_difficulty (guid, difficulty, champions, tier) VALUES (%u, %u, %u, %u)",
            guid, uint32(s.difficulty), uint32(s.champions), uint32(s.tier));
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
        return d;
    }

    DifficultyGroup DifficultyNear(WorldObject* at, Player* anchor)
    {
        DifficultyGroup g;
        if (!at)
            return g;
        float const radius = sArpgConfig.Get().scaleRadius;
        std::vector<int> levels, diffs, modes, tiers;
        auto add = [&](Player* p)
        {
            DifficultyPick const d = DifficultyOf(p);
            levels.push_back(int(p->GetLevel()));
            diffs.push_back(d.difficulty);
            modes.push_back(d.champions);
            tiers.push_back(d.tier);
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
            " max=" + std::to_string(sArpgConfig.Get().difficultyMaxLevel);
    }
}
