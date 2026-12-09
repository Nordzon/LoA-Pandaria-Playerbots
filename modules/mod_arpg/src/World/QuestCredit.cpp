#include "World/QuestCredit.h"

#include "DatabaseEnv.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "Test/TestEvents.h"

#include <mutex>
#include <unordered_map>

namespace Arpg::World
{
    namespace
    {
        struct Row { uint32 credit = 0; uint32 castSpell = 0; };

        std::mutex g_lock;
        std::unordered_map<uint32, Row> g_rows;   // spell id -> what casting it gives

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
        std::lock_guard<std::mutex> l(g_lock);
        g_rows = rows;
        return "quest credit spells " + std::to_string(g_rows.size());
    }

    bool ApplyQuestCredit(Player* p, unsigned spellId, std::string& out)
    {
        Row row;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_rows.find(spellId);
            if (it == g_rows.end())
            {
                out = "no row for spell " + std::to_string(spellId);
                return false;
            }
            row = it->second;
        }
        if (row.castSpell)
            p->CastSpell(p, row.castSpell, true);
        if (row.credit)
            p->KilledMonsterCredit(row.credit);
        out = "spell=" + std::to_string(spellId) + " credit=" + std::to_string(row.credit) + " cast=" + std::to_string(row.castSpell);
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "quest credit " + out);
        return true;
    }

    void InstallQuestCredit()
    {
        RegisterSpellScript(spell_arpg_quest_credit);
    }
}
