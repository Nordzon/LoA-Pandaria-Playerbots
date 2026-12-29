#include "World/QuestBreadcrumbs.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Chat.h"
#include "Core/Breadcrumbs.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "World.h"

#include <memory>
#include <mutex>
#include <unordered_map>

namespace Arpg::World
{
    namespace
    {
        struct Entry
        {
            Core::QuestLinks asCrumb;    // breadcrumb = true when the quest is one
            Core::QuestLinks asQuest;    // same links, breadcrumb = false (for players of a race / class it is not for)
            uint32 races = 0;            // 0 = all
            uint32 classes = 0;
        };
        using Index = std::unordered_map<uint32, Entry>;

        std::shared_ptr<Index const> g_index;
        std::mutex g_lock;
        size_t g_crumbs = 0;

        std::shared_ptr<Index const> Current()
        {
            std::lock_guard<std::mutex> l(g_lock);
            return g_index;
        }

        bool Credits(Player const* player, uint32 questId, std::shared_ptr<Index const> const& idx, std::vector<uint32_t>& credit)
        {
            if (!idx)
                return false;
            uint32 raceMask = player->GetRaceMask(), classMask = player->GetClassMask();
            auto links = [&](uint32_t id) -> Core::QuestLinks const*
            {
                auto it = idx->find(id);
                if (it == idx->end())
                    return nullptr;
                Entry const& e = it->second;
                bool forMe = (!e.races || (e.races & raceMask)) && (!e.classes || (e.classes & classMask));
                return forMe ? &e.asCrumb : &e.asQuest;
            };
            auto done = [player](uint32_t id) { return player->IsQuestRewarded(id); };
            return Core::PrereqsSkippable(questId, links, done, credit) && !credit.empty();
        }

        bool QuestPrereqSkippable(Player const* player, uint32 questId)
        {
            if (!player || !sArpgConfig.Get().skipBreadcrumbs)
                return false;
            std::vector<uint32_t> credit;
            return Credits(player, questId, Current(), credit);
        }

        void CreditBreadcrumb(Player* player, Quest const* q)
        {
            player->ArpgMarkQuestRewarded(q->GetQuestId());
            uint32 xp = 0;
            int32 money = 0;
            if (sArpgConfig.Get().breadcrumbRewards)
            {
                if (player->GetLevel() < ::World::instance()->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
                {
                    xp = uint32(q->XPValue(player) * ::World::instance()->getRate(RATE_XP_QUEST, player));
                    if (xp)
                        player->GiveXP(xp, nullptr);
                }
                money = q->GetRewOrReqMoney(player);
                if (money > 0)
                    player->ModifyMoney(money);
            }
            ChatHandler(player->GetSession()).PSendSysMessage("|cff66ccff[ARPG]|r Skipped lead-in quest credited: %s (%u XP, %u copper).",
                q->GetLogTitle().c_str(), xp, uint32(std::max(money, 0)));
        }

        class BreadcrumbPlayerScript : public PlayerScript
        {
        public:
            BreadcrumbPlayerScript() : PlayerScript("arpg_quest_breadcrumbs") { }

            void OnQuestAdded(Player* player, Quest const* quest) override
            {
                if (!player || !quest || !sArpgConfig.Get().skipBreadcrumbs)
                    return;
                std::vector<uint32_t> credit;
                if (!Credits(player, quest->GetQuestId(), Current(), credit))
                    return;
                for (uint32_t id : credit)
                    if (Quest const* q = sObjectMgr->GetQuestTemplate(id))
                        if (!player->IsQuestRewarded(id))
                            CreditBreadcrumb(player, q);
            }
        };
    }

    std::string LoadQuestBreadcrumbs()
    {
        auto idx = std::make_shared<Index>();
        size_t crumbs = 0;
        for (auto const& [id, q] : sObjectMgr->GetQuestTemplates())
        {
            Core::BreadcrumbFacts f;
            f.objectives = int(q->GetObjectives().size());
            f.event = q->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
            f.rewardItems = int(q->GetRewItemsCount() + q->GetRewChoiceItemsCount());
            f.rewardSpell = q->GetRewSpell();
            f.repeatable = q->IsRepeatable() || q->IsDailyOrWeekly() || q->IsSeasonal();
            f.exclusiveGroup = q->GetExclusiveGroup();
            f.requiredSkill = q->GetRequiredSkill();
            auto c = sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(id);
            auto g = sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(id);
            f.hasEnder = c.begin() != c.end() || g.begin() != g.end();

            Entry e;
            e.asQuest.prev = q->GetPrevQuestId();
            e.asQuest.dependents.assign(q->DependentPreviousQuests.begin(), q->DependentPreviousQuests.end());
            e.asCrumb = e.asQuest;
            e.asCrumb.breadcrumb = Core::IsBreadcrumb(f);
            e.races = q->GetAllowableRaces();
            e.classes = q->GetAllowableClasses();
            if (e.asCrumb.breadcrumb)
                ++crumbs;
            (*idx)[id] = std::move(e);
        }
        std::lock_guard<std::mutex> l(g_lock);
        g_index = std::move(idx);
        g_crumbs = crumbs;
        return "breadcrumbs=" + std::to_string(crumbs);
    }

    std::string DescribeBreadcrumbSkip(Player const* player, unsigned questId)
    {
        auto idx = Current();
        std::string out = "quest=" + std::to_string(questId);
        if (idx)
        {
            auto it = idx->find(questId);
            out += " breadcrumb=" + std::string(it != idx->end() && it->second.asCrumb.breadcrumb ? "1" : "0");
        }
        std::vector<uint32_t> credit;
        bool ok = Credits(player, questId, idx, credit);
        out += " skippable=" + std::string(ok ? "1" : "0") + " credit=";
        for (size_t i = 0; i < credit.size(); ++i)
            out += (i ? "," : "") + std::to_string(credit[i]);
        if (credit.empty())
            out += "-";
        out += " enabled=" + std::string(sArpgConfig.Get().skipBreadcrumbs ? "1" : "0");
        return out;
    }

    void InstallQuestBreadcrumbs()
    {
        ArpgHooks::QuestPrereqSkippable = &QuestPrereqSkippable;
        new BreadcrumbPlayerScript();
    }
}
