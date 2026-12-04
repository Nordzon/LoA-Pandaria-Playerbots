#include "Character/Hearthstone.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"

namespace
{
    uint32 const HearthSpell = 8690;
    uint32 const HearthItem = 6948;

    class ArpgHearthstoneScript : public PlayerScript
    {
    public:
        ArpgHearthstoneScript() : PlayerScript("arpg_hearthstone") { }

        void OnSpellCast(Player* p, Spell* spell, bool /*skipCheck*/) override
        {
            if (!p || !spell || spell->GetSpellInfo()->Id != HearthSpell)
                return;
            int const secs = sArpgConfig.Get().m9.hearthCooldownSec;
            if (secs <= 0)
                return;
            uint32 const category = spell->GetSpellInfo()->GetCategory();
            // After the cast has started its own (30 min) cooldown.
            p->Schedule(Milliseconds(500), [secs, category](Unit* u)
            {
                Player* pl = u ? u->ToPlayer() : nullptr;
                if (!pl)
                    return;
                SpellHistory* h = pl->GetSpellHistory();
                h->RemoveCooldown(HearthSpell, true);
                h->AddCooldown(HearthSpell, HearthItem, int64(secs) * IN_MILLISECONDS, category, int64(secs) * IN_MILLISECONDS);
                h->SendCooldown(HearthSpell, secs * IN_MILLISECONDS);
                Arpg::TestEvents::Record(pl->GetGUID().GetCounter(), "hearthstone cooldown=" + std::to_string(secs) +
                    " delay=" + std::to_string(h->GetCooldownDelay(HearthSpell, HearthItem)));
            });
        }
    };
}

namespace Arpg::Character
{
    void InstallHearthstone()
    {
        new ArpgHearthstoneScript();
    }
}
