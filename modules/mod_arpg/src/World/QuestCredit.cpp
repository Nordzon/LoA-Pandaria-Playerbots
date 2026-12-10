#include "World/QuestCredit.h"

#include "DatabaseEnv.h"
#include "Creature.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Group.h"
#include "Timer.h"
#include "QuestDef.h"
#include "Scaling/WorldScaling.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "Test/TestEvents.h"
#include "ArpgHooks.h"
#include "ArpgConfig.h"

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
        struct NearRow { uint32 entry = 0; float range = 0; uint32 credit = 0; };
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

        // "Explore X" objectives whose credit bunny / area trigger is missing: entering the area gives the credit.
        class ArpgQuestAreaScript : public PlayerScript
        {
        public:
            ArpgQuestAreaScript() : PlayerScript("arpg_quest_area_credit") { }

            void OnUpdate(Player* player, uint32 /*diff*/) override
            {
                if (!Arpg::Scaling::IsRealPlayer(player) || !player->IsInWorld())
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
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    if (g_kills.find(killed->GetEntry()) == g_kills.end())
                        return;
                }
                std::vector<Player*> who{ killer };
                if (Group* g = killer->GetGroup())
                    for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                        if (Player* m = ref->GetSource())
                            if (m != killer && m->IsInWorld() && m->IsInMap(killed) && m->IsWithinDistInMap(killed, KillGroupRange))
                                who.push_back(m);
                std::string out;
                for (Player* m : who)
                    ApplyKillCredit(m, killed->GetEntry(), out);
            }

            void OnLogout(Player* player) override
            {
                std::lock_guard<std::mutex> l(g_lock);
                g_lastArea.erase(player->GetGUID().GetCounter());
                g_passState.erase(player->GetGUID().GetCounter());
            }
        };
    }

    std::string LoadQuestCredit()
    {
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
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, creature_entry, `range`, credit_entry FROM arpg_quest_spell_near_credit"))
            do
            {
                Field* f = r->Fetch();
                nearRows[f[0].GetUInt32()].push_back({ f[1].GetUInt32(), f[2].GetFloat(), f[3].GetUInt32() });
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
        g_areas = areas;
        g_lastArea.clear();
        g_pass = pass;
        g_near = nearRows;
        return "quest credit spells " + std::to_string(g_rows.size()) + " near " + std::to_string(nearCount) + " areas " +
               std::to_string(areaRows) + " pass " + std::to_string(g_pass.size()) + " kill " + std::to_string(killCount);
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
            std::list<Creature*> found;
            p->GetCreatureListWithEntryInGrid(found, n.entry, n.range);
            if (!found.empty())
            {
                p->KilledMonsterCredit(n.credit);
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
        ArpgHooks::TalkOnHello = &TalkOnHello;
    }
}
