#include "Loot/Jackpot.h"

#include "ArpgConfig.h"
#include "Core/DropTable.h"
#include "Loot/AffixRoller.h"
#include "Loot/Blanks.h"
#include "Loot/BossPity.h"
#include "Loot/GiveItem.h"
#include "Loot/PersonalLoot.h"
#include "Loot/ZoneLevels.h"
#include "Monsters/Champions.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "Creature.h"
#include "Group.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

namespace
{
    bool Counts(Creature* c)
    {
        CreatureTemplate const* t = c->GetCreatureTemplate();
        if (!t || c->IsPet() || c->IsTotem() || c->GetCharmerOrOwnerPlayerOrPlayerItself())
            return false;
        return t->type != CREATURE_TYPE_CRITTER && t->type != CREATURE_TYPE_NON_COMBAT_PET && t->type != CREATURE_TYPE_TOTEM;
    }

    // The jackpot item for one player (0 = no luck). A Unique leaves its pending mark, the planner turns the base into it.
    uint32 Roll(Player* p, Creature* killed, std::string& quality)
    {
        auto const& m = sArpgConfig.Get().m9;
        Arpg::Core::DropPoint rates = Arpg::Core::JackpotRates(m.jackpotChancePct, m.jackpotBlue, m.jackpotPurple, m.jackpotUnique);
        if (Arpg::Loot::PendingUnique(p, false) == killed->GetEntry())
        {
            rates.epic += rates.unique;   // this kill already owes the player a Unique (Superunique, boss): one mark per kill
            rates.unique = 0.0;
        }
        uint32 item = Arpg::Monsters::DropTableItem(p, killed, { rates }, 0, quality);
        // Low levels have hardly any blues / purples and get a lower quality: the blank of that slot in the quality won.
        uint32 const want = quality == "purple" ? uint32(ITEM_QUALITY_EPIC) : quality == "blue" ? uint32(ITEM_QUALITY_RARE) : 0u;
        ItemTemplate const* t = item ? sObjectMgr->GetItemTemplate(item) : nullptr;
        if (t && t->Quality < want)
        {
            int const level = Arpg::Loot::LootLevelFor(p);
            uint32 const blank = Arpg::Loot::BlankFor(t->InventoryType, t->Class, t->SubClass, want, level, Arpg::Loot::SpecMainStat(p));
            ItemTemplate const* b = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
            if (b && int(b->RequiredLevel) <= int(p->GetLevel()))
                item = blank;
            else
                quality = t->Quality == ITEM_QUALITY_RARE ? "blue" : "green";
        }
        return item;
    }

    void Tell(Player* p, Creature* killed, uint32 item, std::string const& quality, char const* how)
    {
        char const* text = quality == "unique" ? "|cffff8000a Unique|r" : quality == "purple" ? "|cffa335eea purple item|r"
            : quality == "blue" ? "|cff0070dda blue item|r" : "|cff1eff00a green item|r";
        ChatHandler(p->GetSession()).PSendSysMessage("|cffffd100Jackpot!|r %s dropped %s%s.", killed->GetName().c_str(), text, how);
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "jackpot quality=" + quality + " item=" + std::to_string(item) +
            " from=" + std::to_string(killed->GetEntry()));
    }

    class ArpgJackpotPlayerScript : public PlayerScript
    {
    public:
        ArpgJackpotPlayerScript() : PlayerScript("arpg_jackpot") { }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            Arpg::Settings const& s = sArpgConfig.Get();
            if (!killer || !killed || !s.lootEnabled || s.m9.jackpotChancePct <= 0.0f || !Counts(killed))
                return;
            std::string quality;
            if (Arpg::Scaling::IsRealPlayer(killer))
            {
                if (uint32 item = Roll(killer, killed, quality))
                {
                    Arpg::Monsters::AddLootItem(killed->loot, item);
                    killed->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
                    Tell(killer, killed, item, quality, "");
                }
                for (Player* m : Arpg::Loot::PersonalRecipients(killer, killed))
                    if (uint32 item = Roll(m, killed, quality))
                    {
                        Arpg::Loot::AddPersonalItem(m, killed, item);
                        Tell(m, killed, item, quality, ", it is in your bags");
                    }
                return;
            }
            // A party bot's killing blow: the corpse may be the bot's, so the real players of its group get theirs at once.
            Group* g = killer->GetGroup();
            for (GroupReference* ref = g ? g->GetFirstMember() : nullptr; ref; ref = ref->next())
            {
                Player* m = ref->GetSource();
                if (!m || !m->IsInWorld() || !Arpg::Scaling::IsRealPlayer(m) || m->GetMap() != killed->GetMap() ||
                    !m->IsWithinDist(killed, s.personalLootRange))
                    continue;
                if (uint32 item = Roll(m, killed, quality))
                {
                    bool mailed = false;
                    Arpg::Loot::GiveItem(m, item, 1, killed->GetEntry(), "Jackpot", mailed);
                    Tell(m, killed, item, quality, mailed ? ", it is in your mail" : ", it is in your bags");
                }
            }
        }
    };
}

namespace Arpg::Loot
{
    void InstallJackpot()
    {
        new ArpgJackpotPlayerScript();
    }
}
