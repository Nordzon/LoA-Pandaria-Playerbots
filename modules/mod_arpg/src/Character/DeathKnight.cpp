#include "Character/DeathKnight.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <map>
#include <mutex>
#include <set>
#include <vector>

namespace Arpg::Character
{
    namespace
    {
        uint32 const PlateMailSkill = 293;
        uint32 const PlateMailLevel = 40;   // like Warriors / Paladins (owner 2026-12-01: "Yes, agreed")

        struct LevelOriginal { uint32 base, spell; };
        std::map<SpellInfo*, LevelOriginal> g_levels;   // SpellInfo we changed -> its original levels
        SkillRaceClassInfoEntry* g_plateRow = nullptr;
        uint32 g_plateOriginal = 0;

        struct Skip { uint32 quest; uint32 thenAdd; };
        std::mutex g_lock;
        std::vector<Skip> g_skips;                       // in order
        std::map<uint32, uint32> g_spellLevel;           // spell -> level (for .arpg dk info)
        std::map<uint32, uint32> g_questTaught;          // class / rune spell -> level: taught at that level (Acherus quests
                                                         // teach Death Gate, Runeforging and the runes; no level-up does)
        std::set<uint32> g_acherusItems;                 // every Death Knight start-outfit item (CharStartOutfit class 6)

        bool Enabled() { return sArpgConfig.Get().m9.dkLevelOne; }

        // m15c (owner 2026-12-03 "my worgen has ALL flight paths"): the core gives Death Knights every old-continent flight
        // path at each create / login / level-up (made for level-55 DKs). Level-1 DKs discover them like everyone else;
        // nodes already saved on a character stay.
        uint32 KnownTaxiNodes(Player* p)
        {
            uint32 n = 0;
            for (uint32 i = 0; i < sTaxiNodesStore.GetNumRows(); ++i)
                if (sTaxiNodesStore.LookupEntry(i) && p->m_taxi.IsTaximaskNodeKnown(i))
                    ++n;
            return n;
        }

        bool ClassTaxiNodes(uint32 chrClass)
        {
            return !(chrClass == CLASS_DEATH_KNIGHT && Enabled());
        }

        template <class F> void ForEachVariant(uint32 id, F&& f)
        {
            std::set<SpellInfo const*> seen;
            for (uint32 d = 0; d < MAX_DIFFICULTY; ++d)
                if (SpellInfo const* info = sSpellMgr->GetSpellInfo(id, Difficulty(d)))
                    if (seen.insert(info).second)
                        f(const_cast<SpellInfo*>(info));
        }

        void RestoreAll()
        {
            for (auto const& [info, o] : g_levels)
            {
                info->BaseLevel = o.base;
                info->SpellLevel = o.spell;
            }
            g_levels.clear();
            if (g_plateRow)
                g_plateRow->ReqLevel = g_plateOriginal;
            g_plateRow = nullptr;
        }

        void Rec(Player* p, std::string const& s)
        {
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), s);
        }

        // The race's Warrior outfit instead of the Acherus one (level-55 epics). At the first login: the core saves a new
        // character before its create hook runs, so a change made there is lost (test-dk 2026-12-01).
        void ReplaceAcherusOutfit(Player* p)
        {
            std::set<uint32> acherus;
            {
                std::lock_guard<std::mutex> l(g_lock);
                acherus = g_acherusItems;
            }
            uint32 removed = 0;
            for (uint32 id : acherus)
                if (uint32 n = p->GetItemCount(id, true))
                {
                    p->DestroyItemCount(id, n, true, false);
                    removed += n;
                }
            if (!removed)
                return;
            CharStartOutfitEntry const* w = sDBCManager.GetCharStartOutfitEntry(p->GetRace(), CLASS_WARRIOR, p->GetGender());
            if (!w)
                return;
            int given = 0;
            for (int j = 0; j < MAX_OUTFIT_ITEMS; ++j)
            {
                if (w->ItemID[j] <= 0)
                    continue;
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(uint32(w->ItemID[j]));
                if (!proto)
                    continue;
                uint32 count = std::max<uint32>(1, proto->BuyCount);
                if (proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_FOOD_DRINK)
                    count = std::min<uint32>(4, proto->GetMaxStackSize());
                given += p->StoreNewItemInBestSlots(proto->ItemId, count) ? 1 : 0;
            }
            Rec(p, "dk outfit acherus_removed=" + std::to_string(removed) + " warrior_items=" + std::to_string(given));
            // The core cast the create spells (playercreateinfo_cast_spell) before this swap; cast them again so the ones
            // that act on the outfit see it (Pandaren: "Remove weapon" takes the Trainee's Sword the first quest gives back,
            // m15b). Spells that do not apply twice do nothing (a quest already in the log, an aura already on).
            if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(p->GetRace(), p->GetClass()))
                for (uint32 spell : info->castSpells)
                {
                    p->CastSpell(p, spell, true);
                    Rec(p, "dk recast create spell=" + std::to_string(spell));
                }
        }

        void LearnQuestTaught(Player* p)
        {
            std::map<uint32, uint32> spells;
            {
                std::lock_guard<std::mutex> l(g_lock);
                spells = g_questTaught;
            }
            for (auto const& [spell, level] : spells)
                if (level <= p->GetLevel() && !p->HasSpell(spell) && sSpellMgr->GetSpellInfo(spell))
                {
                    p->LearnSpell(spell, false);
                    Rec(p, "dk learn spell=" + std::to_string(spell));
                }
        }

        // A Death Knight spell known before its level (the core casts Frost Presence on every new DK from
        // playercreateinfo_cast_spell, which also teaches it): unlearn it and drop its aura until the level comes.
        void RemoveEarlySpells(Player* p)
        {
            std::map<uint32, uint32> levels;
            {
                std::lock_guard<std::mutex> l(g_lock);
                levels = g_spellLevel;
            }
            for (auto const& [spell, level] : levels)
                if (level > p->GetLevel() && (p->HasSpell(spell) || p->HasAura(spell)))
                {
                    p->RemoveAurasDueToSpell(spell);
                    if (p->HasSpell(spell))
                        p->RemoveSpell(spell, false, false);
                    Rec(p, "dk unlearn early spell=" + std::to_string(spell) + " level=" + std::to_string(level));
                }
        }

        class DeathKnightPlayerScript : public PlayerScript
        {
        public:
            DeathKnightPlayerScript() : PlayerScript("arpg_death_knight") { }

            void OnLogin(Player* player) override
            {
                if (!Enabled() || player->GetClass() != CLASS_DEATH_KNIGHT)
                    return;
                if (player->GetLevel() < 55)
                    ReplaceAcherusOutfit(player);
                RemoveEarlySpells(player);
                LearnQuestTaught(player);
                RunDeathKnightQuestSkip(player);
            }

            void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
            {
                if (Enabled() && player->GetClass() == CLASS_DEATH_KNIGHT)
                {
                    RemoveEarlySpells(player);
                    LearnQuestTaught(player);
                }
            }

            void OnQuestRewarded(Player* player, Quest const* /*quest*/) override
            {
                if (Enabled() && player->GetClass() == CLASS_DEATH_KNIGHT)
                    RunDeathKnightQuestSkip(player);
            }
        };
    }

    std::string LoadDeathKnight()
    {
        RestoreAll();
        std::vector<Skip> skips;
        std::map<uint32, uint32> levels;
        if (QueryResult r = WorldDatabase.Query("SELECT quest_id, then_add FROM arpg_dk_quest_skip ORDER BY ord"))
            do
            {
                Field* f = r->Fetch();
                skips.push_back({ f[0].GetUInt32(), f[1].GetUInt32() });
            } while (r->NextRow());
        std::map<uint32, uint32> taught;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, level, spec FROM arpg_dk_spell_level"))
            do
            {
                Field* f = r->Fetch();
                levels[f[0].GetUInt32()] = f[1].GetUInt8();
                std::string const spec = f[2].GetString();
                if (spec == "all" || spec == "rune")   // spec spells come with the specialization (core)
                    taught[f[0].GetUInt32()] = f[1].GetUInt8();
            } while (r->NextRow());
        std::set<uint32> acherus;
        for (uint32 i = 0; i < sCharStartOutfitStore.GetNumRows(); ++i)
            if (CharStartOutfitEntry const* e = sCharStartOutfitStore.LookupEntry(i))
                if (e->ClassID == CLASS_DEATH_KNIGHT)
                    for (int j = 0; j < MAX_OUTFIT_ITEMS; ++j)
                        if (e->ItemID[j] > 0)
                            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(uint32(e->ItemID[j])))
                                acherus.insert(proto->ItemId);   // gear and the level-55 food (Black Mushroom)
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_skips = skips;
            g_spellLevel = levels;
            g_questTaught = taught;
            g_acherusItems = acherus;
        }
        if (!Enabled())
            return "death knights: level 55 (off)";
        uint32 changed = 0;
        for (auto const& [spell, level] : levels)
            ForEachVariant(spell, [&](SpellInfo* info)
            {
                if (!g_levels.count(info))
                    g_levels[info] = { info->BaseLevel, info->SpellLevel };
                info->SpellLevel = level;
                info->BaseLevel = std::min(info->BaseLevel, level);   // spell scaling starts at the new level
                ++changed;
            });
        for (uint32 i = 0; i < sSkillRaceClassInfoStore.GetNumRows(); ++i)
            if (SkillRaceClassInfoEntry const* e = sSkillRaceClassInfoStore.LookupEntry(i))
                if (e->SkillID == PlateMailSkill && e->ClassMask == (1u << (CLASS_DEATH_KNIGHT - 1)))
                {
                    g_plateRow = const_cast<SkillRaceClassInfoEntry*>(e);
                    g_plateOriginal = e->ReqLevel;
                    g_plateRow->ReqLevel = PlateMailLevel;
                }
        return "death knights: level 1, spells=" + std::to_string(levels.size()) + " (" + std::to_string(changed) +
            " infos), acherus_items=" + std::to_string(acherus.size()) + ", skips=" + std::to_string(skips.size()) + (g_plateRow ? ", plate at 40" : ", plate row not found");
    }

    void InstallDeathKnight()
    {
        ArpgHooks::ClassTaxiNodes = &ClassTaxiNodes;
        new DeathKnightPlayerScript();
    }

    int RunDeathKnightQuestSkip(Player* player)
    {
        std::vector<Skip> skips;
        {
            std::lock_guard<std::mutex> l(g_lock);
            skips = g_skips;
        }
        int done = 0;
        uint32 prev = 0;   // each row needs the one before it (the chain's order)
        for (Skip const& s : skips)
        {
            Quest const* q = sObjectMgr->GetQuestTemplate(s.quest);
            if (!q)
                continue;
            if (!player->GetQuestRewardStatus(s.quest))
            {
                if (prev && !player->GetQuestRewardStatus(prev))
                    break;
                if (!player->SatisfyQuestPreviousQuest(q, false))
                    break;
                player->ArpgMarkQuestRewarded(s.quest);
                Rec(player, "dk skip quest=" + std::to_string(s.quest));
                ++done;
            }
            if (s.thenAdd)
                if (Quest const* next = sObjectMgr->GetQuestTemplate(s.thenAdd))
                    if (player->GetQuestStatus(s.thenAdd) == QUEST_STATUS_NONE && !player->GetQuestRewardStatus(s.thenAdd) &&
                        player->CanAddQuest(next, false) && player->SatisfyQuestPreviousQuest(next, false))
                    {
                        player->AddQuestAndCheckCompletion(next, nullptr);
                        Rec(player, "dk add quest=" + std::to_string(s.thenAdd));
                        ++done;
                    }
            prev = s.quest;
        }
        return done;
    }

    std::string DescribeDeathKnight(Player* player)
    {
        std::map<uint32, uint32> levels;
        std::vector<Skip> skips;
        {
            std::lock_guard<std::mutex> l(g_lock);
            levels = g_spellLevel;
            skips = g_skips;
        }
        uint32 known = 0, due = 0, early = 0;
        for (auto const& [spell, level] : levels)
        {
            bool const has = player->HasSpell(spell);
            known += has ? 1 : 0;
            due += level <= player->GetLevel() ? 1 : 0;
            early += has && level > player->GetLevel() ? 1 : 0;
        }
        std::string skipped;
        for (Skip const& s : skips)
            if (player->GetQuestRewardStatus(s.quest))
                skipped += (skipped.empty() ? "" : ",") + std::to_string(s.quest);
        return "class=" + std::to_string(player->GetClass()) + " level=" + std::to_string(player->GetLevel()) + " map=" +
            std::to_string(player->GetMapId()) + " zone=" + std::to_string(player->GetZoneId()) + " plate=" +
            (player->HasSkill(PlateMailSkill) ? "1" : "0") + " kit_known=" + std::to_string(known) + " kit_due=" +
            std::to_string(due) + " kit_early=" + std::to_string(early) + " plague_strike=" + (player->HasSpell(45462) ? "1" : "0") +
            " presence_aura=" + (player->HasAura(48266) ? "frost" : player->HasAura(48263) ? "blood" : player->HasAura(48265) ? "unholy" : "none") +
            " death_grip=" + (player->HasSpell(49576) ? "1" : "0") + " death_gate=" + (player->HasSpell(50977) ? "1" : "0") +
            " skipped=" + (skipped.empty() ? "none" : skipped) + " taxi_nodes=" + std::to_string(KnownTaxiNodes(player));
    }
}
