#include "Character/WarlockTank.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"

namespace
{
    uint32 const DarkApotheosis = 114168;
    uint32 const DemonicHide = 910170;

    class ArpgWarlockTankScript : public UnitScript
    {
    public:
        ArpgWarlockTankScript() : UnitScript("arpg_warlock_tank") { }

        void OnAuraApply(Unit* unit, Aura* aura) override
        {
            if (!unit || !aura || aura->GetId() != DarkApotheosis || unit->GetTypeId() != TYPEID_PLAYER)
                return;
            int const pct = sArpgConfig.Get().m9.warlockTankCritPct;
            if (pct <= 0 || !sSpellMgr->GetSpellInfo(DemonicHide))
                return;
            unit->RemoveAurasDueToSpell(DemonicHide);
            if (Aura* hide = unit->AddAura(DemonicHide, unit))
            {
                if (AuraEffect* e = hide->GetEffect(0))
                    e->ChangeAmount(float(-pct));
                Arpg::TestEvents::Record(unit->GetGUID().GetCounter(), "warlock tank hide=" + std::to_string(pct));
            }
        }

        void OnAuraRemove(Unit* unit, AuraApplication* aurApp, AuraRemoveMode /*mode*/) override
        {
            if (!unit || !aurApp || aurApp->GetBase()->GetId() != DarkApotheosis)
                return;
            if (unit->HasAura(DemonicHide))
            {
                unit->RemoveAurasDueToSpell(DemonicHide);
                Arpg::TestEvents::Record(unit->GetGUID().GetCounter(), "warlock tank hide=0");
            }
        }
    };
}

namespace Arpg::Character
{
    void InstallWarlockTank()
    {
        new ArpgWarlockTankScript();
    }
}
