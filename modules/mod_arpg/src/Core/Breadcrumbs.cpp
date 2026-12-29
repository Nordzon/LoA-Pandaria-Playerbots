#include "Breadcrumbs.h"

#include <algorithm>

namespace Arpg::Core
{
    bool IsBreadcrumb(BreadcrumbFacts const& f)
    {
        return f.objectives == 0 && !f.event && f.rewardItems == 0 && f.rewardSpell == 0 && !f.repeatable && f.exclusiveGroup == 0
            && f.requiredSkill == 0 && f.hasEnder;
    }

    namespace
    {
        // Can `questId` itself count as done: already done, or a breadcrumb whose own prerequisites can be met.
        bool Satisfiable(uint32_t questId, LinksLookup const& links, IsDone const& done, std::vector<uint32_t>& credit, int depth);

        bool Prereqs(uint32_t questId, LinksLookup const& links, IsDone const& done, std::vector<uint32_t>& credit, int depth)
        {
            QuestLinks const* l = links(questId);
            if (!l)
                return true;
            if (l->prev < 0 && !done(uint32_t(-l->prev)))
                return false;                                   // "must be taken" links are not ours to bend
            if (l->prev > 0 && !Satisfiable(uint32_t(l->prev), links, done, credit, depth))
                return false;
            if (l->dependents.empty())
                return true;
            for (uint32_t d : l->dependents)
                if (done(d))
                    return true;
            for (uint32_t d : l->dependents)                    // none done: the first one that can be skipped
            {
                std::vector<uint32_t> trial = credit;
                if (Satisfiable(d, links, done, trial, depth))
                {
                    credit = std::move(trial);
                    return true;
                }
            }
            return false;
        }

        bool Satisfiable(uint32_t questId, LinksLookup const& links, IsDone const& done, std::vector<uint32_t>& credit, int depth)
        {
            if (done(questId) || std::find(credit.begin(), credit.end(), questId) != credit.end())
                return true;
            QuestLinks const* l = links(questId);
            if (!l || !l->breadcrumb || depth <= 0)
                return false;
            if (!Prereqs(questId, links, done, credit, depth - 1))
                return false;
            credit.push_back(questId);                          // after its own prerequisites: oldest first
            return true;
        }
    }

    bool PrereqsSkippable(uint32_t questId, LinksLookup const& links, IsDone const& done, std::vector<uint32_t>& credit,
                          int maxDepth)
    {
        credit.clear();
        std::vector<uint32_t> c;
        if (!Prereqs(questId, links, done, c, maxDepth))
            return false;
        credit = std::move(c);
        return true;
    }
}
