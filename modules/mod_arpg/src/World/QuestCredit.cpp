#include "World/QuestCredit.h"

#include "DatabaseEnv.h"
#include "Creature.h"
#include "GameObject.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Group.h"
#include "Timer.h"
#include "QuestDef.h"
#include "Scaling/WorldScaling.h"
#include "Monsters/Champions.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "Test/TestEvents.h"
#include "ArpgHooks.h"
#include "ArpgConfig.h"
#include "MotionMaster.h"
#include "PetDefines.h"
#include "TemporarySummon.h"

#include <mutex>
#include <algorithm>
#include <list>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Arpg::World
{
    namespace
    {
        struct Row { uint32 credit = 0; uint32 castSpell = 0; };

        std::mutex g_lock;
        std::unordered_map<uint32, Row> g_rows;   // spell id -> what casting it gives
        // Spells used "near" quest NPCs (arpg_quest_spell_near_credit): casting gives the credit of each listed NPC in range.
        // is_object = 1: the entry is a gameobject (quest pass 33: a tribute at Uther's statue, dousing a Wickerman).
        // event_quest: also mark that quest's event as happened when in range (quests flagged EXPLORATION_OR_EVENT, whose
        // retail quest-complete spell comes from a script we do not have; pass 33: Honoring a Hero).
        struct NearRow { uint32 entry = 0; float range = 0; uint32 credit = 0; bool object = false; uint32 eventQuest = 0; };
        std::unordered_map<uint32, std::vector<NearRow>> g_near;   // spell id -> NPCs it works on
        struct AreaRow { uint32 quest = 0; uint32 credit = 0; };
        std::unordered_map<uint32, std::vector<AreaRow>> g_areas;   // area id -> "explore" credits (arpg_quest_area_credit)
        std::unordered_map<uint32, uint32> g_lastArea;              // character guid -> area seen last update
        // "Fly through the checkpoint" objectives (arpg_quest_pass_credit): coming within range of a spawn of `entry` while the
        // quest is open gives the credit, once per spawn per character; needObjective (quest_objective.id) must be done first.
        struct PassRow { uint32 entry = 0; float range = 0; uint32 quest = 0; uint32 credit = 0; uint32 needObjective = 0; uint32 amount = 1; };
        std::vector<PassRow> g_pass;
        struct PassState { uint32 nextMs = 0; std::unordered_set<uint64> done; };   // done: (credit << 32) | spawn guid low
        std::unordered_map<uint32, PassState> g_passState;          // character guid -> what they already passed
        // Kills that stand in for a scripted scene (arpg_quest_kill_credit): killing `entry` gives `amount` x credit while the quest is open.
        struct KillRow { uint32 quest = 0; uint32 credit = 0; uint32 amount = 1; };
        std::unordered_map<uint32, std::vector<KillRow>> g_kills;   // creature entry -> credits
        float const KillGroupRange = 100.0f;                        // group members this close to the kill share it
        uint32 const PassCheckMs = 500;

        uint32 CheckPassCredit(Player* player, bool now = false)
        {
            std::vector<PassRow> rows;
            uint32 const guid = player->GetGUID().GetCounter();
            {
                std::lock_guard<std::mutex> l(g_lock);
                if (g_pass.empty())
                    return 0;
                PassState& st = g_passState[guid];
                uint32 const ms = getMSTime();
                if (!now && ms < st.nextMs)
                    return 0;
                st.nextMs = ms + PassCheckMs;
                for (PassRow const& r : g_pass)
                    if (player->GetQuestStatus(r.quest) == QUEST_STATUS_INCOMPLETE)
                        rows.push_back(r);
                if (rows.empty())
                {
                    st.done.clear();   // quest done / dropped: a new attempt starts from zero
                    return 0;
                }
            }
            uint32 given = 0;
            for (PassRow const& r : rows)
            {
                if (r.needObjective)
                {
                    QuestObjective const* obj = sObjectMgr->GetQuestObjective(r.needObjective);
                    Quest const* q = obj ? sObjectMgr->GetQuestTemplate(obj->QuestID) : nullptr;
                    if (!q || !player->IsQuestObjectiveComplete(q, *obj))
                        continue;
                }
                std::list<Creature*> inRange;
                player->GetCreatureListWithEntryInGrid(inRange, r.entry, r.range);
                for (Creature* c : inRange)
                {
                    uint64 const key = (uint64(r.credit) << 32) | c->GetGUID().GetCounter();
                    {
                        std::lock_guard<std::mutex> l(g_lock);
                        if (!g_passState[guid].done.insert(key).second)
                            continue;
                    }
                    for (uint32 k = 0; k < r.amount; ++k)
                        player->KilledMonsterCredit(r.credit);
                    given += r.amount;
                    Arpg::TestEvents::Record(guid, "quest pass credit entry=" + std::to_string(r.entry) + " credit=" + std::to_string(r.credit));
                }
            }
            return given;
        }

        // "Speak to X" objectives: upstream credits them only from a spell click (gossip line commented out), so opening the NPC counts.
        bool TalkOnHello(Player* player, Creature* /*creature*/)
        {
            return player && sArpgConfig.Get().m9.questTalkOnHello;
        }

        class spell_arpg_quest_credit : public SpellScript
        {
            PrepareSpellScript(spell_arpg_quest_credit);

            void HandleAfterCast()
            {
                Unit* caster = GetOriginalCaster() ? GetOriginalCaster() : GetCaster();
                Player* p = caster ? caster->ToPlayer() : nullptr;
                if (!p)
                    return;
                std::string out;
                ApplyQuestCredit(p, GetSpellInfo()->Id, out);
            }

            void Register() override
            {
                AfterCast += SpellCastFn(spell_arpg_quest_credit::HandleAfterCast);
            }
        };

        // "Weaken it so the follower can finish it" objectives (arpg_quest_weaken, quest pass 32, owner 2026-12-15: Lunk's
        // Cranky Little Dwarfs). Hits from a player with the quest open cannot take the creature below floor_pct; at the floor
        // it stops fighting (friendly, immune, stays put), the player's own follower (helper_entry, a personal summon the
        // creature's script cannot find) runs in and strikes once, the creature falls asleep, the player (and group members
        // within 40 yd with the quest) get credit_entry, and after sleep_ms it is restored and despawned (normal respawn).
        // Players without the quest kill it normally.
        struct WeakenRow { uint32 quest = 0; float floorPct = 20.0f; uint32 helper = 0; uint32 credit = 0; uint32 emote = 36; uint32 sleepMs = 4000; };
        std::unordered_map<uint32, WeakenRow> g_weaken;   // creature entry -> rule (under g_lock)

        enum class WeakStep { Pending, Walking, Asleep };
        struct Weakened
        {
            ObjectGuid creature, helper;
            WeakStep step = WeakStep::Pending;
            uint32 since = 0;          // getMSTime() the step started
            uint32 origFaction = 0;
        };
        std::mutex g_weakLock;
        std::unordered_map<uint64, std::vector<Weakened>> g_weak;   // player guid -> creatures that player weakened
        std::unordered_set<uint64> g_weakCreatures;                  // creature guids taken (any player)

        bool WeakenRule(uint32 entry, WeakenRow& out)
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_weaken.find(entry);
            if (it == g_weaken.end())
                return false;
            out = it->second;
            return true;
        }

        void RecordWeak(Player* p, std::string const& text)
        {
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "quest weaken " + text);
        }

        Creature* FindHelper(Player* p, uint32 entry)
        {
            std::list<Creature*> list;
            p->GetCreatureListWithEntryInGrid(list, entry, 80.0f);
            for (Creature* c : list)
                if (c->IsAlive() && c->IsSummon() && c->ToTempSummon()->GetSummonerGUID() == p->GetGUID())
                    return c;
            return nullptr;
        }

        // The floor (damage hook, before the hit lands): clamp, and queue the creature for its owner's next update.
        class ArpgQuestWeakenUnitScript : public UnitScript
        {
        public:
            ArpgQuestWeakenUnitScript() : UnitScript("arpg_quest_weaken") { }

            void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
            {
                if (!attacker || !victim || victim->GetTypeId() != TYPEID_UNIT || !damage)
                    return;
                WeakenRow r;
                if (!WeakenRule(victim->GetEntry(), r))
                    return;
                uint64 const cg = victim->GetGUID().GetRawValue();
                {
                    std::lock_guard<std::mutex> l(g_weakLock);
                    if (g_weakCreatures.count(cg))
                    {
                        damage = 0;   // already weakened by someone with the quest: nobody finishes it off
                        return;
                    }
                }
                Player* p = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
                if (!p || p->GetQuestStatus(r.quest) != QUEST_STATUS_INCOMPLETE)
                    return;
                uint32 const floor = std::max<uint32>(1, uint32(victim->CountPctFromMaxHealth(r.floorPct)));
                uint32 const hp = uint32(victim->GetHealth());
                if (hp > floor && damage < hp - floor)
                    return;
                damage = hp > floor ? hp - floor : 0;
                std::lock_guard<std::mutex> l(g_weakLock);
                g_weakCreatures.insert(cg);
                Weakened w;
                w.creature = victim->GetGUID();
                w.since = getMSTime();
                g_weak[p->GetGUID().GetRawValue()].push_back(w);
            }
        };

        void ReleaseWeak(Weakened const& w)
        {
            std::lock_guard<std::mutex> l(g_weakLock);
            g_weakCreatures.erase(w.creature.GetRawValue());
        }

        // Runs in the player's update (same map as the creature): weaken -> helper walks in -> strike + sleep + credit -> despawn.
        void UpdateWeakened(Player* p)
        {
            std::vector<Weakened> list;
            {
                std::lock_guard<std::mutex> l(g_weakLock);
                auto it = g_weak.find(p->GetGUID().GetRawValue());
                if (it == g_weak.end())
                    return;
                list.swap(it->second);
                g_weak.erase(it);
            }
            uint32 const now = getMSTime();
            std::vector<Weakened> keep;
            for (Weakened& w : list)
            {
                Creature* c = ObjectAccessor::GetCreature(*p, w.creature);
                WeakenRow r;
                if (!c || !c->IsAlive() || !WeakenRule(c->GetEntry(), r))
                {
                    ReleaseWeak(w);
                    continue;
                }
                if (w.step == WeakStep::Pending)
                {
                    // Out of the fight, stays where it is at the floor (no regen, home = here).
                    w.origFaction = c->GetFaction();
                    c->SetHomePosition(c->GetPosition());
                    c->setRegeneratingHealth(false);
                    c->SetReactState(REACT_PASSIVE);
                    c->AttackStop();
                    c->CombatStop(true);
                    c->SetFaction(35);
                    c->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    c->GetMotionMaster()->Clear();
                    c->GetMotionMaster()->MoveIdle();
                    c->StopMoving();
                    c->SetStandState(UNIT_STAND_STATE_KNEEL);
                    Creature* h = r.helper ? FindHelper(p, r.helper) : nullptr;
                    if (h)
                    {
                        w.helper = h->GetGUID();
                        h->SetReactState(REACT_PASSIVE);
                        h->AttackStop();
                        h->GetMotionMaster()->Clear();
                        h->GetMotionMaster()->MoveChase(c, 1.0f, 0.0f);
                    }
                    RecordWeak(p, "entry=" + std::to_string(c->GetEntry()) + " hp_pct=" + std::to_string(int(c->GetHealthPct() + 0.5f)) +
                        " helper=" + (h ? std::to_string(h->GetEntry()) : std::string("none")));
                    w.step = WeakStep::Walking;
                    w.since = now;
                    keep.push_back(w);
                    continue;
                }
                if (w.step == WeakStep::Walking)
                {
                    Creature* h = w.helper.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*p, w.helper);
                    bool const arrived = h && h->IsWithinDistInMap(c, 3.5f);
                    uint32 const waited = getMSTimeDiff(w.since, now);
                    if (!arrived && waited < (h ? 8000u : 1500u))
                    {
                        keep.push_back(w);
                        continue;
                    }
                    if (h && !arrived)   // stuck (terrain, far away): it steps up to the dwarf
                        h->NearTeleportTo(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), h->GetOrientation());
                    if (h)
                    {
                        h->SetFacingToObject(c);
                        if (r.emote)
                            h->HandleEmoteCommand(Emote(r.emote));
                    }
                    c->SetStandState(UNIT_STAND_STATE_SLEEP);
                    // Credit: the player and group members within 40 yd with the quest open.
                    std::vector<Player*> who{ p };
                    if (Group* g = p->GetGroup())
                        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                            if (Player* m = ref->GetSource())
                                if (m != p && m->IsInWorld() && m->IsInMap(c) && m->IsWithinDistInMap(c, 40.0f))
                                    who.push_back(m);
                    uint32 given = 0;
                    for (Player* m : who)
                        if (m->GetQuestStatus(r.quest) == QUEST_STATUS_INCOMPLETE)
                        {
                            m->KilledMonsterCredit(r.credit);
                            ++given;
                        }
                    if (h)
                        h->GetMotionMaster()->MoveFollow(p, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
                    RecordWeak(p, "asleep entry=" + std::to_string(c->GetEntry()) + " credit=" + std::to_string(r.credit) +
                        " given=" + std::to_string(given) + " helper_arrived=" + (arrived ? "1" : "0"));
                    w.step = WeakStep::Asleep;
                    w.since = now;
                    keep.push_back(w);
                    continue;
                }
                // Asleep: after sleep_ms put it back as it was and despawn it (it respawns on its normal timer).
                if (getMSTimeDiff(w.since, now) < r.sleepMs)
                {
                    keep.push_back(w);
                    continue;
                }
                c->SetFaction(w.origFaction);
                c->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                c->setRegeneratingHealth(true);
                c->SetReactState(REACT_AGGRESSIVE);
                c->SetStandState(UNIT_STAND_STATE_STAND);
                c->DespawnOrUnsummon();
                ReleaseWeak(w);
            }
            if (!keep.empty())
            {
                std::lock_guard<std::mutex> l(g_weakLock);
                auto& v = g_weak[p->GetGUID().GetRawValue()];
                v.insert(v.end(), keep.begin(), keep.end());
            }
        }

        // "Explore X" objectives whose credit bunny / area trigger is missing: entering the area gives the credit.
        class ArpgQuestAreaScript : public PlayerScript
        {
        public:
            ArpgQuestAreaScript() : PlayerScript("arpg_quest_area_credit") { }

            void OnUpdate(Player* player, uint32 /*diff*/) override
            {
                if (!player->IsInWorld())
                    return;
                UpdateWeakened(player);   // quest pass 32 (any player: the test character too)
                if (!Arpg::Scaling::IsRealPlayer(player))
                    return;
                CheckPassCredit(player);
                uint32 const area = player->GetAreaId();
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    uint32& last = g_lastArea[player->GetGUID().GetCounter()];
                    if (last == area)
                        return;
                    last = area;
                    if (g_areas.find(area) == g_areas.end())
                        return;
                }
                std::string out;
                ApplyAreaCredit(player, area, out);
            }

            void OnCreatureKill(Player* killer, Creature* killed) override
            {
                if (!killer || !killed)
                    return;
                // A Champion / Superunique tag copy (entry + offset) counts as its plain creature (pass 34).
                uint32 entry = killed->GetEntry();
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    if (g_kills.find(entry) == g_kills.end())
                    {
                        entry = Arpg::Monsters::BaseEntry(entry);
                        if (g_kills.find(entry) == g_kills.end())
                            return;
                    }
                }
                std::vector<Player*> who{ killer };
                if (Group* g = killer->GetGroup())
                    for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                        if (Player* m = ref->GetSource())
                            if (m != killer && m->IsInWorld() && m->IsInMap(killed) && m->IsWithinDistInMap(killed, KillGroupRange))
                                who.push_back(m);
                std::string out;
                for (Player* m : who)
                    ApplyKillCredit(m, entry, out);
            }

            void OnLogout(Player* player) override
            {
                {
                    // Weakened creatures of this player stay friendly at the floor until their sleep ends: finish them now.
                    std::lock_guard<std::mutex> l(g_weakLock);
                    auto it = g_weak.find(player->GetGUID().GetRawValue());
                    if (it != g_weak.end())
                    {
                        for (Weakened const& w : it->second)
                            if (Creature* c = ObjectAccessor::GetCreature(*player, w.creature))
                            {
                                if (w.step != WeakStep::Pending)
                                {
                                    c->SetFaction(w.origFaction);
                                    c->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                                    c->setRegeneratingHealth(true);
                                    c->SetReactState(REACT_AGGRESSIVE);
                                    c->SetStandState(UNIT_STAND_STATE_STAND);
                                }
                                c->DespawnOrUnsummon();
                                g_weakCreatures.erase(w.creature.GetRawValue());
                            }
                            else
                                g_weakCreatures.erase(w.creature.GetRawValue());
                        g_weak.erase(it);
                    }
                }
                std::lock_guard<std::mutex> l(g_lock);
                g_lastArea.erase(player->GetGUID().GetCounter());
                g_passState.erase(player->GetGUID().GetCounter());
            }
        };
    }

    std::string LoadQuestCredit()
    {
        std::unordered_map<uint32, WeakenRow> weaken;
        if (QueryResult r = WorldDatabase.Query("SELECT creature_entry, quest_id, floor_pct, helper_entry, credit_entry, helper_emote, "
                                                "sleep_ms FROM arpg_quest_weaken"))
            do
            {
                Field* f = r->Fetch();
                WeakenRow w;
                w.quest = f[1].GetUInt32();
                w.floorPct = std::clamp(f[2].GetFloat(), 1.0f, 99.0f);
                w.helper = f[3].GetUInt32();
                w.credit = f[4].GetUInt32();
                w.emote = f[5].GetUInt32();
                w.sleepMs = f[6].GetUInt32();
                weaken[f[0].GetUInt32()] = w;
            } while (r->NextRow());
        std::unordered_map<uint32, Row> rows;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, credit_entry, cast_spell FROM arpg_quest_spell_credit"))
            do
            {
                Field* f = r->Fetch();
                rows[f[0].GetUInt32()] = { f[1].GetUInt32(), f[2].GetUInt32() };
            } while (r->NextRow());
        std::unordered_map<uint32, std::vector<AreaRow>> areas;
        uint32 areaRows = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT area_id, quest_id, credit_entry FROM arpg_quest_area_credit"))
            do
            {
                Field* f = r->Fetch();
                areas[f[0].GetUInt32()].push_back({ f[1].GetUInt32(), f[2].GetUInt32() });
                ++areaRows;
            } while (r->NextRow());
        std::unordered_map<uint32, std::vector<NearRow>> nearRows;
        uint32 nearCount = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, creature_entry, `range`, credit_entry, is_object, event_quest FROM arpg_quest_spell_near_credit"))
            do
            {
                Field* f = r->Fetch();
                nearRows[f[0].GetUInt32()].push_back({ f[1].GetUInt32(), f[2].GetFloat(), f[3].GetUInt32(), f[4].GetUInt8() != 0, f[5].GetUInt32() });
                ++nearCount;
            } while (r->NextRow());
        std::vector<PassRow> pass;
        if (QueryResult r = WorldDatabase.Query("SELECT creature_entry, `range`, quest_id, credit_entry, need_objective, amount FROM arpg_quest_pass_credit"))
            do
            {
                Field* f = r->Fetch();
                pass.push_back({ f[0].GetUInt32(), f[1].GetFloat(), f[2].GetUInt32(), f[3].GetUInt32(), f[4].GetUInt32(), std::max<uint32>(1, f[5].GetUInt8()) });
            } while (r->NextRow());
        std::unordered_map<uint32, std::vector<KillRow>> kills;
        uint32 killCount = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT creature_entry, quest_id, credit_entry, amount FROM arpg_quest_kill_credit"))
            do
            {
                Field* f = r->Fetch();
                kills[f[0].GetUInt32()].push_back({ f[1].GetUInt32(), f[2].GetUInt32(), std::max<uint32>(1, f[3].GetUInt8()) });
                ++killCount;
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_kills = kills;
        g_rows = rows;
        g_weaken = weaken;
        g_areas = areas;
        g_lastArea.clear();
        g_pass = pass;
        g_near = nearRows;
        return "quest credit spells " + std::to_string(g_rows.size()) + " near " + std::to_string(nearCount) + " areas " +
               std::to_string(areaRows) + " pass " + std::to_string(g_pass.size()) + " kill " + std::to_string(killCount) +
               " weaken " + std::to_string(g_weaken.size());
    }

    unsigned CheckQuestPassCredit(Player* p)
    {
        return CheckPassCredit(p, true);
    }

    bool ApplyAreaCredit(Player* p, unsigned areaId, std::string& out)
    {
        std::vector<AreaRow> rows;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_areas.find(areaId);
            if (it == g_areas.end())
            {
                out = "no row for area " + std::to_string(areaId);
                return false;
            }
            rows = it->second;
        }
        uint32 given = 0;
        for (AreaRow const& r : rows)
            if (p->GetQuestStatus(r.quest) == QUEST_STATUS_INCOMPLETE)
            {
                p->KilledMonsterCredit(r.credit);
                ++given;
            }
        out = "area=" + std::to_string(areaId) + " given=" + std::to_string(given);
        if (given)
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "quest credit " + out);
        return true;
    }

    bool ApplyKillCredit(Player* p, unsigned entry, std::string& out)
    {
        std::vector<KillRow> rows;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_kills.find(entry);
            if (it == g_kills.end())
            {
                out = "no row for creature " + std::to_string(entry);
                return false;
            }
            rows = it->second;
        }
        uint32 given = 0;
        for (KillRow const& r : rows)
            if (p->GetQuestStatus(r.quest) == QUEST_STATUS_INCOMPLETE)
                for (uint32 k = 0; k < r.amount; ++k, ++given)
                    p->KilledMonsterCredit(r.credit);
        out = "kill=" + std::to_string(entry) + " given=" + std::to_string(given);
        if (given)
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "quest credit " + out);
        return true;
    }

    bool ApplyQuestCredit(Player* p, unsigned spellId, std::string& out)
    {
        Row row;
        std::vector<NearRow> nearRows;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_rows.find(spellId);
            auto nt = g_near.find(spellId);
            if (it == g_rows.end() && nt == g_near.end())
            {
                out = "no row for spell " + std::to_string(spellId);
                return false;
            }
            if (it != g_rows.end())
                row = it->second;
            if (nt != g_near.end())
                nearRows = nt->second;
        }
        uint32 nearGiven = 0;
        for (NearRow const& n : nearRows)
        {
            bool inRange = false;
            if (n.object)
            {
                std::list<GameObject*> found;
                p->GetGameObjectListWithEntryInGrid(found, n.entry, n.range);
                inRange = !found.empty();
            }
            else
            {
                std::list<Creature*> found;
                p->GetCreatureListWithEntryInGrid(found, n.entry, n.range);
                inRange = !found.empty();
            }
            if (inRange)
            {
                if (n.credit)
                    p->KilledMonsterCredit(n.credit);
                if (n.eventQuest)
                    p->AreaExploredOrEventHappens(n.eventQuest);
                ++nearGiven;
            }
        }
        if (row.castSpell)
            p->CastSpell(p, row.castSpell, true);
        if (row.credit)
            p->KilledMonsterCredit(row.credit);
        out = "spell=" + std::to_string(spellId) + " credit=" + std::to_string(row.credit) + " cast=" + std::to_string(row.castSpell) +
              (nearRows.empty() ? "" : " near=" + std::to_string(nearGiven));
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "quest credit " + out);
        return true;
    }

    void InstallQuestCredit()
    {
        RegisterSpellScript(spell_arpg_quest_credit);
        new ArpgQuestAreaScript();
        new ArpgQuestWeakenUnitScript();
        ArpgHooks::TalkOnHello = &TalkOnHello;
    }
}
