#include "Dungeons/BossSkills.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/BossSkills.h"
#include "Monsters/Lob.h"
#include "Monsters/Mechanics.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"

#include <cstdio>
#include <list>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    using Arpg::Core::BossSkill;

    float const SearchRange = 60.0f;
    uint32 const TickMs = 500;
    uint32 const ForgetMs = 6000;      // no boss fighting for this long: the next fight starts from the first skill

    struct Fight
    {
        uint32 nextAt = 0;
        uint32 lastSeen = 0;
        uint32 step = 0;
        bool wasActive = false;        // a ground skill was running at the last tick: the pause starts when it ends
        ObjectGuid boss;               // who used the last ground skill
    };

    std::mutex g_lock;
    std::unordered_map<uint32, Fight> g_fights;       // instance id -> rotation
    std::unordered_map<uint32, uint32> g_lastTick;    // player guid -> getMSTime

    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    CreatureDifficultyInfo const* InfoOf(Creature const* c)
    {
        return sObjectMgr->SelectDifficultyInfo(c->GetMap(), c->GetEntry());
    }

    int OriginalLevel(Creature const* c)
    {
        if (auto const* d = InfoOf(c))
            return int(d->LevelMax);
        return int(c->GetCreatureTemplate()->maxlevel);
    }

    float DamageModOf(Creature const* c)
    {
        if (auto const* d = InfoOf(c))
            return d->DamageMod;
        return c->GetCreatureTemplate()->dmg_multiplier;
    }

    bool FiveMan(Map const* map) { return map && map->IsDungeon() && !map->IsRaid(); }

    bool SkillBoss(Creature const* c, Arpg::M9Settings const& m)
    {
        return c && c->IsDungeonBoss() && FiveMan(c->GetMap()) && Arpg::Core::LowLevelBoss(OriginalLevel(c), m.bossSkillMaxLevel);
    }

    // Can be fought right now (not in a talking, flying-away or hidden phase).
    bool Fighting(Creature* c)
    {
        return c->IsAlive() && c->IsInCombat() && !c->IsInEvadeMode() && c->GetVictim() && c->IsVisible() &&
            !c->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
    }

    std::vector<Creature*> CreaturesNear(Player* p, float range)
    {
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, range);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, range);
        std::vector<Creature*> out;
        for (Unit* u : units)
            if (Creature* c = u->ToCreature())
                out.push_back(c);
        return out;
    }

    bool Reachable(Creature* c, Player* p, Arpg::M9Settings const& m)
    {
        return p->IsAlive() && p->IsInWorld() && !p->IsGameMaster() && c->GetExactDist2d(p) <= m.mechRange && c->IsWithinLOSInMap(p);
    }

    bool Use(Creature* c, Player* target, BossSkill skill, Arpg::M9Settings const& m, std::string& out)
    {
        if (skill == BossSkill::Lob)
            return Arpg::Monsters::ForceLob(target, c, std::string(), out, m.bossSkillLobPct);
        bool const quick = skill == BossSkill::Quick;
        return Arpg::Monsters::BossMechanic(target, c, quick, quick ? m.bossSkillQuickPct : m.bossSkillSlowPct, out);
    }

    char const* SkillName(BossSkill s) { return s == BossSkill::Quick ? "quick" : s == BossSkill::Slow ? "slow" : "lob"; }

    void Tick(Player* p)
    {
        Map* map = p->GetMap();
        if (!FiveMan(map) || !Arpg::Scaling::IsRealPlayer(p) || !p->IsAlive())
            return;
        uint32 const now = getMSTime();
        {
            std::lock_guard<std::mutex> l(g_lock);
            uint32& last = g_lastTick[p->GetGUID().GetCounter()];
            if (last && getMSTimeDiff(last, now) < TickMs)
                return;
            last = now;
        }
        Arpg::M9Settings const m = M();
        if (!m.bossSkillOn)
            return;
        std::vector<Player*> real;
        Map::PlayerList const& players = map->GetPlayers();
        for (auto itr = players.begin(); itr != players.end(); ++itr)
            if (Player* o = itr->GetSource())
            {
                if (Arpg::Scaling::IsRealPlayer(o))
                    real.push_back(o);
                else if (!m.bossSkillWithBots)
                    return;
            }
        std::vector<Creature*> bosses;
        for (Creature* c : CreaturesNear(p, SearchRange))
            if (SkillBoss(c, m) && Fighting(c))
                bosses.push_back(c);
        if (bosses.empty())
            return;

        uint32 const pause = urand(m.bossSkillEveryMinMs, m.bossSkillEveryMaxMs);
        Fight f;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (g_fights.size() > 500)
                g_fights.clear();
            Fight& st = g_fights[map->GetInstanceId()];
            bool const fresh = !st.lastSeen || getMSTimeDiff(st.lastSeen, now) > ForgetMs;
            if (fresh)
            {
                st = Fight();
                st.nextAt = now + urand(m.bossSkillFirstMinMs, m.bossSkillFirstMaxMs);
            }
            st.lastSeen = now;
            f = st;
            if (fresh)
                for (Creature* c : bosses)
                    Arpg::Monsters::AbandonMechanic(c);   // left over from a wipe in the middle of a cast
        }
        auto store = [&](Fight const& v)
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_fights[map->GetInstanceId()] = v;
        };
        bool active = false;
        for (Creature* c : bosses)
            active = active || Arpg::Monsters::MechanicRunning(c);
        if (active || f.wasActive)
        {
            // The pause counts from the end of the cast.
            f.wasActive = active;
            f.nextAt = now + pause;
            store(f);
            return;
        }
        BossSkill const skill = Arpg::Core::BossSkillAt(f.step);
        int32 const late = int32(now - f.nextAt);
        // The one that did not go last time (two bosses take turns).
        Creature* boss = bosses.front();
        for (Creature* c : bosses)
            if (c->GetGUID() != f.boss)
                boss = c;
        // A boss that keeps casting its own spells is never cut off: after 3 s it throws the Lob instead (no cast bar).
        bool const useLob = skill == BossSkill::Lob || late > 3000;
        if ((skill == BossSkill::Lob && late >= -1000) || (skill != BossSkill::Lob && late > 1500))
            Arpg::Monsters::PrepareLob(boss);
        if (late < 0)
            return;
        std::vector<Player*> targets;
        for (Player* o : real)
            if (Reachable(boss, o, m))
                targets.push_back(o);
        if (targets.empty() || boss->HasUnitState(UNIT_STATE_STUNNED))
            return;
        if (!useLob && (boss->HasUnitState(UNIT_STATE_CASTING) || boss->GetVehicle()))
            return;
        std::string out;
        BossSkill const now_skill = useLob ? BossSkill::Lob : skill;
        Player* const target = targets[urand(0, uint32(targets.size()) - 1)];
        bool const ok = Use(boss, target, now_skill, m, out);
        f.boss = boss->GetGUID();
        f.wasActive = ok && now_skill != BossSkill::Lob;
        f.nextAt = now + (ok ? pause : 3000);
        if (ok)
            ++f.step;
        store(f);
        Arpg::TestEvents::Record(target->GetGUID().GetCounter(), std::string("boss skill ") + SkillName(now_skill) + " entry=" +
            std::to_string(boss->GetEntry()) + " ok=" + (ok ? "1" : "0") + " " + out);
    }

    // AutoBalance, after a dungeon creature's multipliers are set: extra melee factor.
    float BossMeleeHook(Creature* c, uint8 originalLevel)
    {
        Arpg::M9Settings const m = M();
        if (!c->IsDungeonBoss() || !FiveMan(c->GetMap()) || !Arpg::Core::LowLevelBoss(int(originalLevel), m.bossMinDamageMaxLevel))
            return 1.0f;
        return Arpg::Core::BossDamageFloor(DamageModOf(c), m.bossMinDamage);
    }

    // AutoBalance, a dungeon creature's spell without a scaling class: its multiplier (level step x party size).
    float CreatureSpellHook(SpellInfo const* spell, bool healing, uint8 originalLevel, uint8 level, float multiplier)
    {
        if (Arpg::Monsters::IsLobDebuff(spell->Id))
            return 1.0f;   // already a share of the player's own health
        if (originalLevel == level || !M().dungeonSpellLevelOnce)
            return multiplier;
        Arpg::Core::SpellLevelRule r;
        if (Arpg::Dungeons::SpellRuleOf(spell, healing, r))
            return multiplier * Arpg::Core::SpellGrowthUndo(r, int(originalLevel), int(level));
        return multiplier;
    }

    class ArpgBossSkillPlayerScript : public PlayerScript
    {
    public:
        ArpgBossSkillPlayerScript() : PlayerScript("arpg_boss_skills") { }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (player && player->IsInWorld())
                Tick(player);
        }
    };
}

namespace Arpg::Dungeons
{
    bool SpellRuleOf(SpellInfo const* spell, bool healing, Core::SpellLevelRule& r)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            SpellEffectInfo const& e = spell->Effects[i];
            bool const damage = e.Effect == SPELL_EFFECT_SCHOOL_DAMAGE || e.Effect == SPELL_EFFECT_HEALTH_LEECH ||
                e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || e.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH;
            bool const heal = e.Effect == SPELL_EFFECT_HEAL || e.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL;
            if (healing ? !heal : !damage)
                continue;
            if (e.ScalingMultiplier != 0.0f)
                return false;
            r = Core::SpellLevelRule();
            r.base = float(e.BasePoints) + (e.DieSides > 1 ? float(e.DieSides + 1) / 2.0f : float(e.DieSides));
            r.perLevel = e.RealPointsPerLevel;
            r.baseLevel = int(spell->BaseLevel);
            r.maxLevel = int(spell->MaxLevel);
            r.spellLevel = int(spell->SpellLevel);
            // The same condition as SpellEffectInfo::CalcValue.
            r.levelFormula = !spell->GetSpellScaling() && (spell->Attributes & SPELL_ATTR0_LEVEL_DAMAGE_CALCULATION) &&
                (e.Effect == SPELL_EFFECT_SCHOOL_DAMAGE || e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE);
            return true;
        }
        return false;
    }

    void InstallBossSkills()
    {
        ArpgHooks::InstanceBossMelee = &BossMeleeHook;
        ArpgHooks::InstanceCreatureSpell = &CreatureSpellHook;
        new ArpgBossSkillPlayerScript();
    }

    Creature* NearestDungeonBoss(Player* p, float range)
    {
        Creature* best = nullptr;
        for (Creature* c : CreaturesNear(p, range))
            if (c->IsAlive() && c->IsDungeonBoss() && (!best || p->GetExactDist(c) < p->GetExactDist(best)))
                best = c;
        return best;
    }

    std::string DescribeBoss(Player* p, Creature* c)
    {
        Arpg::M9Settings const m = M();
        int const original = OriginalLevel(c);
        float const mod = DamageModOf(c);
        float const floor = Core::LowLevelBoss(original, m.bossMinDamageMaxLevel) ? Core::BossDamageFloor(mod, m.bossMinDamage) : 1.0f;
        Fight f;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_fights.find(p->GetMap()->GetInstanceId());
            if (it != g_fights.end())
                f = it->second;
        }
        char buf[240];
        std::snprintf(buf, sizeof(buf), "boss entry=%u original=%d level=%u health=%u mod=%.2f floor=%.2f skills=%d fighting=%d next=%s next_ms=%d",
            c->GetEntry(), original, uint32(c->GetLevel()), c->GetMaxHealth(), mod, floor, m.bossSkillOn && SkillBoss(c, m) ? 1 : 0,
            Fighting(c) ? 1 : 0, SkillName(Core::BossSkillAt(f.step)), f.nextAt ? int32(f.nextAt - getMSTime()) : -1);
        return buf;
    }

    bool ForceBossSkill(Player* p, Creature* c, std::string const& skill, std::string& out)
    {
        BossSkill s = BossSkill::Quick;
        if (skill == "slow")
            s = BossSkill::Slow;
        else if (skill == "lob")
            s = BossSkill::Lob;
        else if (skill != "quick")
        {
            out = "unknown skill " + skill + " (quick, slow, lob)";
            return false;
        }
        if (s != BossSkill::Lob && c->HasUnitState(UNIT_STATE_CASTING))
            c->InterruptNonMeleeSpells(true);   // forced: wins over the boss's own cast
        return Use(c, p, s, M(), out);
    }
}
