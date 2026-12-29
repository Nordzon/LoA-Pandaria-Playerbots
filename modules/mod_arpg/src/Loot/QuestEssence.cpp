#include "Loot/QuestEssence.h"

#include "ArpgConfig.h"
#include "Core/QuestEssence.h"
#include "Loot/GiveItem.h"
#include "Monsters/Champions.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "World.h"

namespace Arpg::Loot
{
    namespace
    {
        constexpr uint32 BackPayRow = 0;

        // Hand-ins and logins are rare, so the row is read when needed instead of being kept in memory.
        bool ReadRow(uint32 guid, uint32 quest, int64& value)
        {
            QueryResult r = CharacterDatabase.PQuery("SELECT expires FROM character_arpg_quest_essence WHERE guid = %u AND quest = %u", guid, quest);
            if (!r)
                return false;
            value = int64(r->Fetch()[0].GetUInt64());
            return true;
        }

        // Direct: the next read (another hand-in, a quick relog) must see it.
        void WriteRow(uint32 guid, uint32 quest, int64 value)
        {
            CharacterDatabase.DirectPExecute("REPLACE INTO character_arpg_quest_essence (guid, quest, expires) VALUES (%u, %u, %llu)",
                guid, quest, (unsigned long long)value);
        }

        bool Give(Player* player, uint32 total, std::string const& mailSubject)
        {
            ItemTemplate const* t = sObjectMgr->GetItemTemplate(Arpg::Monsters::SalvagedEssenceItem);
            if (!t)
                return false;
            bool anyMailed = false;
            for (uint32 count : Core::EssenceStacks(total, t->GetMaxStackSize()))
            {
                bool mailed = false;
                GiveItem(player, Arpg::Monsters::SalvagedEssenceItem, count, 0, mailSubject, mailed, false);
                anyMailed |= mailed;
            }
            if (anyMailed)
                ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccff[ARPG]|r Bags full: Salvaged Essence was sent by mail.");
            return true;
        }

        class ArpgQuestEssenceScript : public PlayerScript
        {
        public:
            ArpgQuestEssenceScript() : PlayerScript("arpg_quest_essence") { }

            void OnQuestRewarded(Player* player, Quest const* quest) override
            {
                uint32 const amount = uint32(sArpgConfig.Get().m9.questEssence);
                if (!amount || !player || !quest || !Arpg::Scaling::IsRealPlayer(player))
                    return;
                uint32 const guid = player->GetGUID().GetCounter(), id = quest->GetQuestId();
                bool const periodic = quest->IsDailyOrWeekly() || quest->IsMonthly();
                if (sArpgConfig.Get().m9.questEssenceRepeatDaily && Core::QuestLimitedPerDay(quest->IsRepeatable(), periodic))
                {
                    int64 paidUntil = 0;
                    ReadRow(guid, id, paidUntil);
                    if (!Core::QuestPaysEssence(true, false, paidUntil, int64(time(nullptr))))
                    {
                        ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccff[ARPG]|r This quest gives Salvaged Essence once a day.");
                        Arpg::TestEvents::Record(guid, "quest essence quest=" + std::to_string(id) + " none (paid today)");
                        return;
                    }
                    WriteRow(guid, id, int64(sWorld->GetNextDailyQuestsResetTime()));
                }
                if (Give(player, amount, "Quest essence"))
                    Arpg::TestEvents::Record(guid, "quest essence quest=" + std::to_string(id) + " count=" + std::to_string(amount));
            }

            void OnLogin(Player* player) override
            {
                if (Arpg::Scaling::IsRealPlayer(player))
                    QuestEssenceBackPay(player);
            }
        };
    }

    uint32 QuestEssenceBackPay(Player* player)
    {
        int64 before = 0;
        uint32 const amount = uint32(sArpgConfig.Get().m9.questEssence);
        if (!player || !amount || ReadRow(player->GetGUID().GetCounter(), BackPayRow, before))
            return 0;
        uint32 const guid = player->GetGUID().GetCounter();
        uint32 const quests = uint32(player->GetRewardedQuestCount());
        uint32 const total = sArpgConfig.Get().m9.questEssenceBackPay ? quests * amount : 0;
        WriteRow(guid, BackPayRow, total);   // first: a crash must never pay twice
        if (!total || !Give(player, total, "Essence for your earlier quests"))
            return 0;
        player->SaveToDB();
        ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccff[ARPG]|r Quests now give Salvaged Essence. For the %u you finished before: %u.",
            quests, total);
        TC_LOG_INFO("server.loading", "[ARPG] quest essence back pay: %s quests=%u essences=%u", player->GetName().c_str(), quests, total);
        Arpg::TestEvents::Record(guid, "quest essence backpay quests=" + std::to_string(quests) + " count=" + std::to_string(total));
        return total;
    }

    void ForgetQuestEssence(Player* player)
    {
        CharacterDatabase.DirectPExecute("DELETE FROM character_arpg_quest_essence WHERE guid = %u", player->GetGUID().GetCounter());
    }

    std::string DescribeQuestEssence(Player* player)
    {
        uint32 const guid = player->GetGUID().GetCounter();
        int64 paid = 0;
        bool const settled = ReadRow(guid, BackPayRow, paid);
        QueryResult r = CharacterDatabase.PQuery("SELECT COUNT(*) FROM character_arpg_quest_essence WHERE guid = %u AND quest > 0 AND expires > %llu",
            guid, (unsigned long long)time(nullptr));
        return "quests=" + std::to_string(player->GetRewardedQuestCount()) + " settled=" + (settled ? "1" : "0") + " paid=" + std::to_string(paid) +
            " limited=" + std::to_string(r ? r->Fetch()[0].GetUInt64() : 0) + " essences=" +
            std::to_string(player->GetItemCount(Arpg::Monsters::SalvagedEssenceItem));
    }

    void InstallQuestEssence()
    {
        CharacterDatabase.PExecute("DELETE FROM character_arpg_quest_essence WHERE quest > 0 AND expires <= %llu", (unsigned long long)time(nullptr));
        new ArpgQuestEssenceScript();
    }
}
