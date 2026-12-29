// Optional breadcrumbs - pure rules (quest pass 27, owner 2026-12-12: "breadcrumbs are not required to initiate quest
// chains so I can bounce around zones ... just credit them the breadcrumb"). No game headers.
//
// A breadcrumb here = a quest with nothing to do but walk to its ender: no objectives or event, no item / spell rewards, not
// repeatable, no exclusive group (alternatives can be real choices), no skill requirement. When a quest needs one of
// them (PrevQuestID or the NextQuestID-built dependent list) and the player has not done it, the quest is offered anyway
// and the missing breadcrumbs are credited on accept. Real work (a kill / collect step) still gates: a breadcrumb whose
// own prerequisite is a real quest the player has not done is not skippable.
#ifndef ARPG_CORE_BREADCRUMBS_H
#define ARPG_CORE_BREADCRUMBS_H

#include <cstdint>
#include <functional>
#include <vector>

namespace Arpg::Core
{
    struct BreadcrumbFacts
    {
        int objectives = 0;
        bool event = false;           // finished by an event, area or escort (special flag 2): real work without an objective line
        int rewardItems = 0;          // fixed + choice reward items
        uint32_t rewardSpell = 0;     // spell cast / taught on reward
        bool repeatable = false;      // repeatable, daily, weekly or seasonal
        int32_t exclusiveGroup = 0;
        uint32_t requiredSkill = 0;
        bool hasEnder = false;        // someone takes it in (else it could never be done anyway; leave it alone)
    };

    bool IsBreadcrumb(BreadcrumbFacts const& f);

    struct QuestLinks
    {
        bool breadcrumb = false;
        int32_t prev = 0;                       // PrevQuestID (> 0 = must be rewarded, < 0 = must be taken: never skipped)
        std::vector<uint32_t> dependents;       // DependentPreviousQuests: any one rewarded is enough
    };

    using LinksLookup = std::function<QuestLinks const*(uint32_t questId)>;
    using IsDone = std::function<bool(uint32_t questId)>;

    // The breadcrumbs to credit so that `questId`'s prerequisites are met, oldest first. Returns false when they cannot be
    // met that way (a non-breadcrumb prerequisite not done, a negative PrevQuestID, or a chain deeper than maxDepth).
    // Already-met prerequisites add nothing (an empty list + true = nothing to skip).
    bool PrereqsSkippable(uint32_t questId, LinksLookup const& links, IsDone const& done, std::vector<uint32_t>& credit,
                          int maxDepth = 6);
}

#endif
