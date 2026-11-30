#include "Character/AccountProfessions.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellMgr.h"
#include "WorldSession.h"

#include <algorithm>
#include <unordered_set>

namespace Arpg::Character
{
    namespace
    {
        // Primary and secondary professions (as the companion's Professions menu).
        std::unordered_set<uint32> const Professions = {
            SKILL_ALCHEMY, SKILL_BLACKSMITHING, SKILL_ENCHANTING, SKILL_ENGINEERING, SKILL_HERBALISM, SKILL_INSCRIPTION,
            SKILL_JEWELCRAFTING, SKILL_LEATHERWORKING, SKILL_MINING, SKILL_SKINNING, SKILL_TAILORING, SKILL_COOKING,
            SKILL_FIRST_AID, SKILL_FISHING };

        bool IsProfessionSpell(uint32 spell)
        {
            SkillLineAbilityMapBounds b = sSpellMgr->GetSkillLineAbilityMapBounds(spell);
            for (auto it = b.first; it != b.second; ++it)
                if (Professions.count(it->second->SkillLine))
                    return true;
            return false;
        }

        // Profession rank ("step") for a maximum: 75 Apprentice, 150 Journeyman, ... 600 Zen Master.
        uint16 StepFor(uint16 max)
        {
            return uint16(std::clamp<int>(max / 75, 1, 8));
        }

        class ArpgAccountProfessionsPlayerScript : public PlayerScript
        {
        public:
            ArpgAccountProfessionsPlayerScript() : PlayerScript("arpg_account_professions") { }

            void OnLogin(Player* player) override
            {
                if (!sArpgConfig.Get().m9.accountProfessions || !Arpg::Scaling::IsRealPlayer(player))
                    return;
                SyncAccountProfessions(player);
            }
        };
    }

    std::string SyncAccountProfessions(Player* player)
    {
        uint32 const account = player->GetSession()->GetAccountId();
        uint32 const guid = player->GetGUID().GetCounter();
        // 1. Spells first (learning a rank spell sets up the skill line), only profession ones.
        int spells = 0;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT DISTINCT s.spell FROM character_spell s JOIN characters c ON c.guid = s.guid "
            "WHERE c.account = %u AND c.guid <> %u", account, guid))
            do
            {
                uint32 const spell = r->Fetch()[0].GetUInt32();
                if (player->HasSpell(spell) || !sSpellMgr->GetSpellInfo(spell) || !IsProfessionSpell(spell))
                    continue;
                player->LearnSpell(spell, false);
                ++spells;
            } while (r->NextRow());
        // 2. Skills: the best value and maximum on the account.
        int skills = 0;
        std::string raised;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT s.skill, MAX(s.value), MAX(s.max) FROM character_skills s JOIN characters c "
            "ON c.guid = s.guid WHERE c.account = %u AND c.guid <> %u GROUP BY s.skill", account, guid))
            do
            {
                Field* f = r->Fetch();
                uint16 const skill = f[0].GetUInt16();
                if (!Professions.count(skill))
                    continue;
                uint16 const value = f[1].GetUInt16(), max = f[2].GetUInt16();
                uint16 const curValue = player->HasSkill(skill) ? player->GetPureSkillValue(skill) : 0;
                uint16 const curMax = player->HasSkill(skill) ? player->GetPureMaxSkillValue(skill) : 0;
                if (value <= curValue && max <= curMax)
                    continue;
                uint16 const newMax = std::max(max, curMax), newValue = std::min(std::max(value, curValue), newMax);
                player->SetSkill(skill, StepFor(newMax), newValue, newMax);
                ++skills;
                SkillLineEntry const* line = sSkillLineStore.LookupEntry(skill);
                std::string const name = line ? std::string(line->DisplayName) : std::to_string(skill);
                raised += std::string(raised.empty() ? "" : ", ") + name + " " + std::to_string(newValue) + "/" + std::to_string(newMax);
            } while (r->NextRow());
        std::string const line = "account professions skills=" + std::to_string(skills) + " spells=" + std::to_string(spells);
        if (skills || spells)
        {
            ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccffProfessions shared from your other characters:|r %s%s%d recipes/ranks.",
                raised.c_str(), raised.empty() ? "" : "; ", spells);
            TC_LOG_INFO("server.worldserver", "[ARPG] %s: %s (%s)", player->GetName().c_str(), line.c_str(), raised.c_str());
        }
        Arpg::TestEvents::Record(guid, line);
        return line;
    }

    void InstallAccountProfessions()
    {
        new ArpgAccountProfessionsPlayerScript();
    }
}
