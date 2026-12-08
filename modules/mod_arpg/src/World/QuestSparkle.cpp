#include "World/QuestSparkle.h"

#include "ArpgHooks.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <mutex>
#include <unordered_map>
#include <vector>

namespace Arpg::World
{
    namespace
    {
        // What clicking the object gives (from its spell, one trigger level deep).
        enum class Gives : uint8 { Creature, Item, Quest };
        struct Need { Gives kind; uint32 id; };

        std::once_flag g_once;
        std::unordered_map<uint32, std::vector<Need>> g_needs;   // object entry -> what it gives

        void FromSpell(uint32 spellId, std::vector<Need>& out, int depth)
        {
            SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
            if (!info)
                return;
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                SpellEffectInfo const& e = info->Effects[i];
                switch (e.Effect)
                {
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_PET:
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                        if (e.MiscValue > 0)
                            out.push_back({ Gives::Creature, uint32(e.MiscValue) });
                        break;
                    case SPELL_EFFECT_CREATE_ITEM:
                        if (e.ItemType)
                            out.push_back({ Gives::Item, e.ItemType });
                        break;
                    case SPELL_EFFECT_QUEST_COMPLETE:
                        if (e.MiscValue > 0)
                            out.push_back({ Gives::Quest, uint32(e.MiscValue) });
                        break;
                    case SPELL_EFFECT_TRIGGER_SPELL:
                        if (depth < 1 && e.TriggerSpell)
                            FromSpell(e.TriggerSpell, out, depth + 1);
                        break;
                    default:
                        break;
                }
            }
        }

        void Build()
        {
            // Chests whose loot holds a quest objective item as a normal drop (not quest-only, so the core never marks them):
            // Blade of the Anointed in Scarlet Monastery (owner 2026-12-08) and ~320 more.
            std::unordered_map<uint32, std::vector<uint32>> lootItems;   // loot id -> quest objective items in it
            if (QueryResult r = WorldDatabase.Query("SELECT DISTINCT entry, item FROM gameobject_loot_template WHERE ChanceOrQuestChance > 0 "
                                                    "AND item IN (SELECT objectId FROM quest_objective WHERE type = 1)"))
            {
                do
                {
                    Field* f = r->Fetch();
                    lootItems[f[0].GetUInt32()].push_back(f[1].GetUInt32());
                } while (r->NextRow());
            }
            for (auto const& [entry, tmpl] : *sObjectMgr->GetGameObjectTemplates())
            {
                if (tmpl.type == GAMEOBJECT_TYPE_CHEST)
                {
                    auto it = lootItems.find(tmpl.chest.lootId);
                    if (it != lootItems.end())
                        for (uint32 item : it->second)
                            g_needs[entry].push_back({ Gives::Item, item });
                    continue;
                }
                uint32 spell = 0;
                if (tmpl.type == GAMEOBJECT_TYPE_SPELLCASTER)
                    spell = tmpl.spellcaster.spellId;
                else if (tmpl.type == GAMEOBJECT_TYPE_GOOBER && tmpl.goober.questId == 0)   // goobers with a quest sparkle already
                    spell = tmpl.goober.spellId;
                if (!spell)
                    continue;
                std::vector<Need> needs;
                FromSpell(spell, needs, 0);
                if (!needs.empty())
                    g_needs[entry] = std::move(needs);
            }
        }

        // A summoned creature counts through its kill-credit stand-ins too.
        bool CreatureMatches(uint32 objective, uint32 creature)
        {
            if (objective == creature)
                return true;
            CreatureTemplate const* t = sObjectMgr->GetCreatureTemplate(creature);
            return t && (t->KillCredit[0] == objective || t->KillCredit[1] == objective);
        }

        bool Wants(Player* player, Need const& need)
        {
            for (auto const& [questId, status] : player->getQuestStatusMap())
            {
                if (status.Status != QUEST_STATUS_INCOMPLETE)
                    continue;
                if (need.kind == Gives::Quest)
                {
                    if (questId == need.id)
                        return true;
                    continue;
                }
                Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
                if (!quest)
                    continue;
                for (QuestObjective const& obj : quest->GetObjectives())
                {
                    if (need.kind == Gives::Creature && obj.Type == QUEST_OBJECTIVE_MONSTER && CreatureMatches(obj.ObjectID, need.id) &&
                        int32(player->GetQuestObjectiveCounter(obj.ID)) < obj.Amount)
                        return true;
                    if (need.kind == Gives::Item && obj.Type == QUEST_OBJECTIVE_ITEM && obj.ObjectID == need.id &&
                        int32(player->GetItemCount(need.id, true)) < obj.Amount)
                        return true;
                }
            }
            return false;
        }

        bool SparkleHook(GameObject const* go, Player* player)
        {
            if (!go || !player)
                return false;
            std::call_once(g_once, Build);
            auto it = g_needs.find(go->GetEntry());
            if (it == g_needs.end())
                return false;
            for (Need const& need : it->second)
                if (Wants(player, need))
                    return true;
            return false;
        }
    }

    void InstallQuestSparkle()
    {
        ArpgHooks::GoQuestSparkle = &SparkleHook;
    }
}
