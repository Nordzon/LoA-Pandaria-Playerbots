#include "Scaling/WorldScaling.h"
#include "Loot/ZoneLevels.h"
#include "Core/Paragon.h"
#include "Paragon/Paragon.h"
#include "Character/Difficulty.h"
#include "Core/Difficulty.h"
#include "Core/BossSkills.h"
#include "Dungeons/BossSkills.h"
#include "Dungeons/Gauntlet.h"
#include "Monsters/Lob.h"
#include "Monsters/Superuniques.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Test/TestEvents.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "Timer.h"
#include "WorldSession.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "World.h"
#include <memory>
#include <unordered_set>

#include <cmath>
#include <cstdio>
#include <list>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <algorithm>

namespace
{
    struct ScaledEntry
    {
        uint8 target = 0;     // level the hook returns
        uint8 original = 0;   // level before scaling (the core's own roll)
        bool pinned = false;  // Champion / Superunique / minion (m3): level and multipliers fixed, the tick leaves it alone
        float tier = 1.0f;    // m4 world tier (uncapped zones): health and damage x this on top of the scaling mods
        int diffTier = 0;     // m35 personal tier (average of the real players near): health / damage / XP on top
        float healthMult = 1.0f, damageMult = 1.0f;   // pinned only, on top of the scaling mods
    };

    std::unordered_map<uint64, bool> g_seen;           // creature guid -> already offered to the Champion roll this life
    Arpg::Scaling::NewCandidateFn g_onNewCandidate = nullptr;

    // Map threads update in parallel: every access goes through the mutex.
    std::mutex g_lock;
    std::unordered_map<uint64, ScaledEntry> g_scaled;          // creature guid -> scaling
    std::unordered_map<uint64, uint32> g_lastTick;             // player guid -> getMSTime of last check
    std::unordered_map<uint64, uint32> g_sweepCounter;         // player guid -> ticks since last sweep

    bool FindEntry(Creature* c, ScaledEntry& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_scaled.find(c->GetGUID().GetRawValue());
        if (it == g_scaled.end())
            return false;
        out = it->second;
        return true;
    }

    bool AnyRealPlayerNear(Creature* c, float radius)
    {
        Map::PlayerList const& players = c->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* p = itr->GetSource();
            if (p && p->IsInWorld() && Arpg::Scaling::IsRealPlayer(p) && c->IsWithinDist(p, radius))
                return true;
        }
        return false;
    }

    // Creature::SelectLevel hook (map thread). Spawns/respawns: drop the scaling when no real player is near.
    uint8 CreatureLevelHook(Creature* creature, uint8 /*level*/)
    {
        ScaledEntry e;
        if (!FindEntry(creature, e))
            return 0;
        // Called by our own Scale() (entry just written, the player is near) or by the core on respawn/re-init.
        Arpg::Settings s = sArpgConfig.Get();
        if (e.pinned && creature->IsInWorld() && creature->IsAlive())
            return e.target;
        if (!e.pinned && s.scale.enabled && creature->IsInWorld() && AnyRealPlayerNear(creature, s.scaleRadius * 1.2f))
            return e.target;
        std::lock_guard<std::mutex> l(g_lock);
        g_scaled.erase(creature->GetGUID().GetRawValue());
        return 0;
    }

    bool IsCandidateType(Creature* c)
    {
        if (!c->IsAlive() || c->IsPet() || c->IsSummon() || c->IsTotem() || c->IsGuardian())
            return false;
        if (!c->GetOwnerGUID().IsEmpty() || c->IsTrigger() || c->IsCivilian())
            return false;
        CreatureTemplate const* t = c->GetCreatureTemplate();
        return t && t->type != CREATURE_TYPE_CRITTER;
    }

    void ApplyModsAndRefresh(Creature* c, Arpg::Settings const& s, bool scaled, float extraHealth = 1.0f, float extraDamage = 1.0f)
    {
        float hm = Arpg::Core::HealthMultiplier(s.scale, scaled) * extraHealth;
        float dm = Arpg::Core::DamageMultiplier(s.scale, scaled) * extraDamage;
        if (hm != 1.0f)
        {
            uint32 hp = uint32(c->GetMaxHealth() * hm);
            c->SetCreateHealth(hp);
            c->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(hp));
        }
        if (dm != 1.0f)
            for (WeaponAttackType t : { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK })
            {
                c->SetBaseWeaponDamage(t, MINDAMAGE, c->GetWeaponDamageRange(t, MINDAMAGE) * dm);
                c->SetBaseWeaponDamage(t, MAXDAMAGE, c->GetWeaponDamageRange(t, MAXDAMAGE) * dm);
            }
        c->UpdateAllStats();
        c->SetHealth(c->GetMaxHealth());
    }

    void Scale(Creature* c, uint8 target, uint8 original, Arpg::Settings const& s, float tier = 1.0f, int diffTier = 0)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            ScaledEntry e;
            e.target = target;
            e.original = original;
            e.tier = tier;
            e.diffTier = diffTier;
            g_scaled[c->GetGUID().GetRawValue()] = e;
        }
        c->SelectLevel(c->GetCreatureTemplate(), true); // hook returns `target`; core computes stats for it
        ApplyModsAndRefresh(c, s, true, tier * Arpg::Core::TierMult(diffTier, s.difficultyTierHealthPct),
            tier * Arpg::Core::TierMult(diffTier, s.difficultyTierDamagePct));
    }

    void Revert(Creature* c, Arpg::Settings const& s)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_scaled.erase(c->GetGUID().GetRawValue());
        }
        c->SelectLevel(c->GetCreatureTemplate(), true); // keepLevel: back to the core's original roll
        ApplyModsAndRefresh(c, s, false);
    }

    // Reverts out-of-combat scaled creatures on this player's map that no real player is near (or all, if disabled).
    void Sweep(Player* player, Arpg::Settings const& s)
    {
        std::vector<uint64> guids;
        {
            std::lock_guard<std::mutex> l(g_lock);
            guids.reserve(g_scaled.size());
            for (auto const& kv : g_scaled)
                guids.push_back(kv.first);
        }
        for (uint64 raw : guids)
        {
            ObjectGuid guid(raw);
            Creature* c = ObjectAccessor::GetCreature(*player, guid); // same map only
            ScaledEntry pe;
            if (c && FindEntry(c, pe) && pe.pinned)
            {
                if (!c->IsAlive())   // died without a player kill (bots, other mobs): the respawn starts clean
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    g_scaled.erase(raw);
                    g_seen.erase(raw);
                }
                continue;
            }
            if (!c || !c->IsAlive() || c->IsInCombat())
                continue;
            if (!s.scale.enabled || !AnyRealPlayerNear(c, s.scaleRadius * 1.2f))
                Revert(c, s);
        }
    }

    void Tick(Player* player)
    {
        Arpg::Settings s = sArpgConfig.Get();
        Map* map = player->GetMap();
        if (!map || map->Instanceable())
            return; // open world only (dungeons: m5)

        uint64 pg = player->GetGUID().GetRawValue();
        bool sweep;
        {
            std::lock_guard<std::mutex> l(g_lock);
            sweep = (++g_sweepCounter[pg] % 5) == 0 || !s.scale.enabled;
        }
        if (sweep)
            Sweep(player, s);
        if (!s.scale.enabled || !player->IsAlive())
            return;

        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(player, s.scaleRadius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(player, units, check);
        Cell::VisitAllObjects(player, searcher, s.scaleRadius);
        // m8 (owner 2026-11-27): with several real players, the world tier follows Arpg.Paragon.WorldTierMode over their
        // Paragon levels; m35 (owner 2026-12-16): the level is their average, plus their average personal difficulty and tier.
        std::vector<Player*> real;
        Map::PlayerList const& mapPlayers = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = mapPlayers.begin(); itr != mapPlayers.end(); ++itr)
            if (Player* rp = itr->GetSource())
                if (rp != player && rp->IsInWorld() && Arpg::Scaling::IsRealPlayer(rp) && rp->IsWithinDist(player, s.scaleRadius * 2.0f))
                    real.push_back(rp);

        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            if (!c || !IsCandidateType(c) || c->IsInCombat()) // in combat (e.g. with a bot): keep its level
                continue;
            if (!player->IsValidAttackTarget(c))
                continue; // vendors, guards of your faction, quest givers stay as they are
            ScaledEntry e;
            bool known = FindEntry(c, e);
            if (known && e.pinned)
                continue;
            if (g_onNewCandidate)
            {
                bool first;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    first = g_seen.emplace(c->GetGUID().GetRawValue(), true).second;
                }
                if (first && g_onNewCandidate(c, player))
                    continue;   // it became a Champion (pinned)
            }
            uint8 original = known ? e.original : c->GetLevel();
            std::vector<int> paragons{ Arpg::Paragon::ParagonLevel(player) };
            std::vector<int> levels{ int(player->GetLevel()) }, diffs, tiers;
            {
                Arpg::Character::DifficultyPick const d = Arpg::Character::DifficultyOf(player);
                diffs.push_back(d.difficulty);
                tiers.push_back(d.tier);
            }
            for (Player* rp : real)
                if (c->IsWithinDist(rp, s.scaleRadius))
                {
                    levels.push_back(int(rp->GetLevel()));
                    paragons.push_back(Arpg::Paragon::ParagonLevel(rp));
                    Arpg::Character::DifficultyPick const d = Arpg::Character::DifficultyOf(rp);
                    diffs.push_back(d.difficulty);
                    tiers.push_back(d.tier);
                }
            int const playerLevel = Arpg::Core::AverageRounded(levels);
            int const difficulty = Arpg::Core::AverageRounded(diffs);
            int const diffTier = Arpg::Core::AverageRounded(tiers);
            // Zone cap (task 4.9): scale to at most the zone's max level + Arpg.Scale.ZoneCapAbove (Vale: no cap).
            // m35: the difficulty goes on top of the zone-capped level, then the cap applies again.
            auto const zone = Arpg::Loot::ZoneLevelsFor(c->GetZoneId(), c->GetAreaId());
            int effective = Arpg::Core::LootLevel(playerLevel, zone, s.scaleZoneCapAbove, false);
            uint8 target = Arpg::Core::ScaledLevel(s.scale, original, effective, c->GetGUID().GetCounter(), difficulty);
            if (target && difficulty > 0)
            {
                // The zone cap holds with a difficulty too: never above zone max + ZoneCapAbove (or the difficulty-0 level).
                int const zoneCap = Arpg::Core::LootLevel(255, zone, s.scaleZoneCapAbove, false);
                int const plain = Arpg::Core::ScaledLevel(s.scale, original, effective, c->GetGUID().GetCounter(), 0);
                int const capped = std::min<int>(target, std::max<int>(zoneCap, plain));
                target = capped > int(original) ? uint8(capped) : 0;
            }
            // World tier (m4, SPEC 4.1 "Paragon grind"): in uncapped zones (the Vale) monsters grow with the player's Paragon.
            float tier = 1.0f;
            if (s.uncappedZones.count(c->GetZoneId()))
                tier = Arpg::Core::WorldTierMultiplier(Arpg::Core::GroupParagonLevel(paragons, s.paragonWorldTierMode),
                    s.paragonWorldTierPct, s.paragonWorldTierCapPct);
            if (target == 0 && (tier > 1.0f || diffTier > 0))
                target = original;   // no level change, but the tier still applies
            if (target == 0)
            {
                if (known)
                {
                    Revert(c, s);
                    Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "revert entry=" + std::to_string(c->GetEntry()) +
                        " spawn=" + std::to_string(c->GetDBTableGUIDLow()) + " level=" + std::to_string(c->GetLevel()));
                }
                continue;
            }
            if (!known || e.target != target || std::fabs(e.tier - tier) > 0.001f || e.diffTier != diffTier)
            {
                Scale(c, target, original, s, tier, diffTier);
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "scale entry=" + std::to_string(c->GetEntry()) +
                    " spawn=" + std::to_string(c->GetDBTableGUIDLow()) + " from=" + std::to_string(original) +
                    " to=" + std::to_string(target) + " hp=" + std::to_string(c->GetMaxHealth()) +
                    (tier > 1.0f ? " tier=" + std::to_string(int(tier * 100 + 0.5f)) : "") +
                    (difficulty > 0 ? " difficulty=" + std::to_string(difficulty) : "") +
                    (diffTier > 0 ? " dtier=" + std::to_string(diffTier) : ""));
            }
        }
    }

    class ArpgScalingPlayerScript : public PlayerScript
    {
    public:
        ArpgScalingPlayerScript() : PlayerScript("arpg_world_scaling") { }

        // m83: full kill XP in zones of an expansion the character has outgrown. The Gauntlet does it itself, before its cap.
        void OnGiveXP(Player* player, uint32& amount, Unit* victim) override
        {
            if (!amount || !victim || Arpg::Dungeons::IsGauntlet(player->GetMap()))
                return;
            uint32 const before = amount, factor = Arpg::Scaling::OldZoneXpFactor(player, victim);
            amount *= factor;
            if (factor > 1 && Arpg::TestEvents::Enabled())
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "old_zone_xp before=" + std::to_string(before) + " xp=" + std::to_string(amount));
        }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (!player->IsInWorld() || !Arpg::Scaling::IsRealPlayer(player))
                return;
            uint32 now = getMSTime();
            uint64 pg = player->GetGUID().GetRawValue();
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& last = g_lastTick[pg];
                if (last != 0 && getMSTimeDiff(last, now) < sArpgConfig.Get().scaleTickMs)
                    return;
                last = now;
            }
            Tick(player);
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_lastTick.erase(player->GetGUID().GetRawValue());
            g_sweepCounter.erase(player->GetGUID().GetRawValue());
        }
    };

    // m59 (owner 2026-12-26): bolts of ordinary monsters took 5% of a damage dealer's health at 20, 13% at 63 and 24% at 70.
    class ArpgSpellScalingUnitScript : public UnitScript
    {
    public:
        ArpgSpellScalingUnitScript() : UnitScript("arpg_world_spell_scaling") { }

        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            Apply(target, attacker, damage, spell);
        }

        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            Apply(target, attacker, damage, spell);
        }

    private:
        static void Apply(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell)
        {
            if (damage <= 0)
                return;
            float const f = Arpg::Scaling::SpellFactor(attacker, target, spell);
            if (f != 1.0f)
                damage = std::max<int32>(1, int32(float(damage) * f));
        }
    };
}

namespace
{
    // Arpg.Respawn.MinSeconds, re-read at most once a second per thread (grid loads call the hook for every spawn).
    uint32 RespawnMinSeconds()
    {
        thread_local uint32 value = 0, readAt = 0;
        uint32 const now = getMSTime();
        if (!readAt || getMSTimeDiff(readAt, now) > 1000)
        {
            value = sArpgConfig.Get().respawnMinSeconds;
            readAt = now ? now : 1;
        }
        return value;
    }

    // Owner 2026-12-13: open-world spawns respawning after 20 s (30,000 of them in the world data) refilled an area behind
    // the player; at least Arpg.Respawn.MinSeconds (180). Instances, critters, triggers and NPCs with a function keep theirs;
    // only ever raised.
    // m38 (owner 2026-12-16): named quest mobs (world table arpg_named_quest_mob) respawn after Arpg.Respawn.NamedQuestSeconds
    // (30) in the open world instead of the minimum. Swapped whole on reload (grid loads read it from map threads).
    std::shared_ptr<std::unordered_set<uint32> const> g_namedQuestMobs = std::make_shared<std::unordered_set<uint32>>();
    std::mutex g_namedLock;

    bool IsNamedQuestMob(uint32 entry)
    {
        std::shared_ptr<std::unordered_set<uint32> const> set;
        {
            std::lock_guard<std::mutex> l(g_namedLock);
            set = g_namedQuestMobs;
        }
        return set->count(entry) != 0;
    }

    void RespawnDelayHook(Creature* c, uint32& delay, uint32& delayMax)
    {
        if (!c)
            return;
        Map* map = c->GetMap();
        CreatureTemplate const* t = c->GetCreatureTemplate();
        if (!map || map->Instanceable() || !t || t->type == CREATURE_TYPE_CRITTER || t->npcflag || t->npcflag2 || c->IsTrigger())
            return;
        uint32 const named = sArpgConfig.Get().respawnNamedQuestSeconds;
        if (named && IsNamedQuestMob(c->GetEntry()))
        {
            delay = named;
            if (delayMax)
                delayMax = named;
            return;
        }
        uint32 const min = RespawnMinSeconds();
        if (!min || delay >= min)
            return;
        delay = min;
        if (delayMax && delayMax < delay)
            delayMax = delay;
    }
}

namespace Arpg::Scaling
{
    std::string LoadNamedQuestMobs()
    {
        auto set = std::make_shared<std::unordered_set<uint32>>();
        if (QueryResult r = WorldDatabase.Query("SELECT `entry` FROM `arpg_named_quest_mob`"))
            do
                set->insert((*r)[0].GetUInt32());
            while (r->NextRow());
        size_t const n = set->size();
        {
            std::lock_guard<std::mutex> l(g_namedLock);
            g_namedQuestMobs = std::move(set);
        }
        return "named quest mobs=" + std::to_string(n) + " respawn=" + std::to_string(sArpgConfig.Get().respawnNamedQuestSeconds) + "s";
    }

    void Install()
    {
        ArpgHooks::CreatureLevel = &CreatureLevelHook;
        ArpgHooks::RespawnDelay = &RespawnDelayHook;
        ArpgHooks::InstanceScaleSkip = [](Creature* c) { return Arpg::Dungeons::IsGauntlet(c->GetMap()); };   // m83
        new ArpgScalingPlayerScript();
        new ArpgSpellScalingUnitScript();
    }

    uint32 OldZoneXpFactor(Player* player, Unit const* victim)
    {
        Creature const* c = victim ? victim->ToCreature() : nullptr;
        if (!c || !sArpgConfig.Get().scaleFullXpOldZones || !IsRealPlayer(player) ||
            player->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) ||
            (player->GetMap()->Instanceable() && !Arpg::Dungeons::IsGauntlet(player->GetMap())))
            return 1;
        return player->GetLevel() >= sDBCManager.GetMaxLevelForExpansion(c->GetCreatureTemplate()->expansion) ? 10 : 1;
    }

    float SpellFactor(Unit* attacker, Unit* victim, SpellInfo const* spell)
    {
        Creature* c = attacker ? attacker->ToCreature() : nullptr;
        if (!c || !victim || !spell || !c->IsInWorld() || (c->GetMap()->Instanceable() && !Arpg::Dungeons::IsGauntlet(c->GetMap())) ||
            c->GetCharmerOrOwnerPlayerOrPlayerItself() ||
            !victim->GetCharmerOrOwnerPlayerOrPlayerItself())
            return 1.0f;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            SpellEffectInfo const& e = spell->Effects[i];
            // Weapon strikes grow with the swing (Arpg.Scale.DamageMod); a share of the health stays that share.
            if (e.Effect == SPELL_EFFECT_WEAPON_DAMAGE || e.Effect == SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL ||
                e.Effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE || e.Effect == SPELL_EFFECT_NORMALIZED_WEAPON_DMG ||
                e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)
                return 1.0f;
        }
        Arpg::Settings const s = sArpgConfig.Get();
        if (spell->Id == s.championNukeSpell || Arpg::Monsters::IsLobDebuff(spell->Id) || Arpg::Monsters::IsSuperuniqueAbility(c, spell->Id))
            return 1.0f;
        ScaledEntry e;
        int const original = FindEntry(c, e) && e.original ? int(e.original) : int(c->GetLevel());
        int const level = int(victim->GetLevel());
        Core::SpellLevelRule rule;
        if (!Arpg::Dungeons::SpellRuleOf(spell, false, rule))
            rule = Core::SpellLevelRule();   // grows by a scaling class: only the level table counts
        // The formula misses the jump in health after 83; numbers Blizzard wrote for these levels are right already.
        float const formula = Core::UsesLevelFormula(rule) ? float(std::max(0, int(s.scaleSpellFormulaPct.ValueAt(level)))) / 100.0f : 1.0f;
        return formula * Core::WorldSpellFactor(s.scaleSpellDamagePct.ValueAt(level), rule, original, level, int(c->GetLevel()), s.scaleSpellExtraLevelPct);
    }

    float TierOf(Creature* creature)
    {
        ScaledEntry e;
        return creature && FindEntry(creature, e) ? std::max(1.0f, e.tier) : 1.0f;
    }

    bool IsRealPlayer(Player* player)
    {
        WorldSession* session = player ? player->GetSession() : nullptr;
        return session && !session->IsBot();
    }

    Creature* FindNearestCandidate(Player* player, float radius)
    {
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(player, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(player, units, check);
        Cell::VisitAllObjects(player, searcher, radius);
        Creature* best = nullptr;
        float bestDist = radius + 1.0f;
        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            if (!c || !IsCandidateType(c) || !player->IsValidAttackTarget(c))
                continue;
            float d = player->GetDistance(c);
            if (d < bestDist)
            {
                best = c;
                bestDist = d;
            }
        }
        return best;
    }

    Creature* FindNearestScaled(Player* player, float radius, bool uncappedOnly)
    {
        Arpg::Settings const s = sArpgConfig.Get();
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(player, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(player, units, check);
        Cell::VisitAllObjects(player, searcher, radius);
        Creature* best = nullptr;
        float bestDist = radius + 1.0f;
        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            ScaledEntry e;
            if (!c || !c->IsAlive() || c->IsInCombat() || (uncappedOnly && !s.uncappedZones.count(c->GetZoneId())) || !FindEntry(c, e) || e.pinned)
                continue;
            float d = player->GetDistance(c);
            if (d < bestDist)
            {
                best = c;
                bestDist = d;
            }
        }
        return best;
    }

    std::string Describe(Creature* c)
    {
        ScaledEntry e;
        bool scaled = FindEntry(c, e);
        CreatureTemplate const* t = c->GetCreatureTemplate();
        char buf[512];
        std::snprintf(buf, sizeof(buf),
            "%s entry=%u spawn=%u level=%u template=%u-%u original=%u scaled=%s hp=%u tier_pct=%d respawn=%u",
            c->GetName().c_str(), c->GetEntry(), c->GetDBTableGUIDLow(), uint32(c->GetLevel()),
            t ? uint32(t->minlevel) : 0u, t ? uint32(t->maxlevel) : 0u, scaled ? uint32(e.original) : uint32(c->GetLevel()),
            scaled ? std::to_string(e.target).c_str() : "none", c->GetMaxHealth(), scaled ? int(e.tier * 100 + 0.5f) : 100,
            c->GetRespawnDelay());
        return buf;
    }

    void Pin(Creature* c, uint8 level, float healthMult, float damageMult)
    {
        Arpg::Settings s = sArpgConfig.Get();
        uint8 original = c->GetLevel();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_scaled.find(c->GetGUID().GetRawValue());
            if (it != g_scaled.end())
                original = it->second.original;
            ScaledEntry e;
            e.target = level;
            e.original = original;
            e.pinned = true;
            e.healthMult = healthMult;
            e.damageMult = damageMult;
            g_scaled[c->GetGUID().GetRawValue()] = e;
            g_seen[c->GetGUID().GetRawValue()] = true;
        }
        c->SelectLevel(c->GetCreatureTemplate(), true);
        ApplyModsAndRefresh(c, s, true, healthMult, damageMult);
    }

    bool IsPinned(Creature* c)
    {
        ScaledEntry e;
        return FindEntry(c, e) && e.pinned;
    }

    void Forget(uint64 rawGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_scaled.erase(rawGuid);
        g_seen.erase(rawGuid);
    }

    void SetNewCandidateHandler(NewCandidateFn fn)
    {
        g_onNewCandidate = fn;
    }

    size_t ScaledCount()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_scaled.size();
    }
}
