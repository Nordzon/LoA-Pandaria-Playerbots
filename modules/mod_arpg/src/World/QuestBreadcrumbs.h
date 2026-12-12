// Optional breadcrumbs (quest pass 27, owner 2026-12-12: "breadcrumbs are not required to initiate quest chains so I can
// bounce around zones ... just credit them the breadcrumb"). Rules in Core/Breadcrumbs.h. A quest whose only missing
// prerequisites are breadcrumbs is offered (core hook ArpgHooks::QuestPrereqSkippable); on accept the breadcrumbs are
// marked done and give their XP + money (Arpg.Quest.SkipBreadcrumbs / Arpg.Quest.BreadcrumbRewards).
#ifndef ARPG_WORLD_QUESTBREADCRUMBS_H
#define ARPG_WORLD_QUESTBREADCRUMBS_H

#include <string>

class Player;

namespace Arpg::World
{
    void InstallQuestBreadcrumbs();
    // Builds the breadcrumb index from the loaded quest templates (startup and .arpg reload).
    std::string LoadQuestBreadcrumbs();
    // ".arpg questchain skip": what accepting questId would credit for this player (no change).
    std::string DescribeBreadcrumbSkip(Player const* player, unsigned questId);
}

#endif
