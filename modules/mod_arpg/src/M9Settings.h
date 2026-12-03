// Tunables of charms, shrines, Treasure Goblins and rifts (changes m9-*). Read from arpg.conf by ArpgConfig::Apply; every key
// starting with Arpg.Charms. / Arpg.Shrine. / Arpg.Goblin. / Arpg.Rift. is accepted by ".arpg config set".
#ifndef ARPG_M9SETTINGS_H
#define ARPG_M9SETTINGS_H

#include "Core/ConfigFile.h"

#include <algorithm>
#include <cstdint>

namespace Arpg
{
    struct M9Settings
    {
        // Charms
        bool charmsEnabled = true;          // Arpg.Charms.Enabled
        bool charmsGrantPouch = true;       // Arpg.Charms.GrantPouch (login: a character without a pouch gets one)
        float charmDrop[5] = { 0.3f, 1.5f, 6.0f, 20.0f, 12.0f };  // Arpg.Charms.DropNormal/Elite/Champion/Superunique/Boss (%)
        int charmWeight[3] = { 70, 25, 5 }; // Arpg.Charms.WeightSmall/Large/Grand
        float charmUniqueSuperuniquePct = 2.0f;  // Arpg.Charms.UniqueSuperunique (% Heart of the Pandaren per Superunique kill)
        uint32_t charmScanMs = 1000;        // Arpg.Charms.ScanMs (how often the pouch is checked)

        // Shrines
        bool shrineEnabled = true;          // Arpg.Shrine.Enabled
        float shrineKillChancePct = 1.0f;   // Arpg.Shrine.KillChance
        uint32_t shrineCooldownS = 240;     // Arpg.Shrine.Cooldown
        uint32_t shrineLifetimeS = 180;     // Arpg.Shrine.Lifetime
        float shrineScale = 0.0f;           // Arpg.Shrine.Scale (0 = the template size; owner 2026-12-01: max half a character)
        bool shrineInDungeons = true;       // Arpg.Shrine.InDungeons
        float shrineGroupRange = 40.0f;     // Arpg.Shrine.GroupRange

        // Treasure Goblins
        bool goblinEnabled = true;          // Arpg.Goblin.Enabled
        float goblinKillChancePct = 0.4f;   // Arpg.Goblin.KillChance
        uint32_t goblinCooldownS = 600;     // Arpg.Goblin.Cooldown
        uint32_t goblinEscapeS = 30;        // Arpg.Goblin.EscapeSeconds (after the first hit)
        uint32_t goblinLifetimeS = 180;     // Arpg.Goblin.Lifetime (never engaged)
        float goblinHealthMult = 8.0f;      // Arpg.Goblin.HealthMult
        uint32_t goblinGoldPerLevel = 3000; // Arpg.Goblin.GoldPerLevel (copper x level)
        int goblinItems = 4;                // Arpg.Goblin.Items
        float goblinBluePct = 50.0f;        // Arpg.Goblin.BlueChance
        float goblinEpicPct = 10.0f;        // Arpg.Goblin.EpicChance
        int goblinEssences = 6;             // Arpg.Goblin.Essences
        float goblinCatalystPct = 25.0f;    // Arpg.Goblin.CatalystChance
        float goblinCharmPct = 35.0f;       // Arpg.Goblin.CharmChance
        float goblinUniqueCharmPct = 5.0f;  // Arpg.Goblin.UniqueCharmChance

        // Rifts
        bool riftEnabled = true;            // Arpg.Rift.Enabled
        float riftHealthGrowth = 1.10f;     // Arpg.Rift.HealthGrowth (x per level)
        float riftDamageGrowth = 1.07f;     // Arpg.Rift.DamageGrowth
        int riftAffixLevel = 2;             // Arpg.Rift.AffixLevel (Fortified / Tyrannical from this level)
        uint32_t riftDefaultParMin = 25;    // Arpg.Rift.DefaultParMinutes
        uint32_t riftDeathPenaltyS = 10;    // Arpg.Rift.DeathPenalty
        int riftRewardItems = 2;            // Arpg.Rift.RewardItems (+ level / 3)
        int riftRewardItemsMax = 8;         // Arpg.Rift.RewardItemsMax
        float riftEpicBasePct = 10.0f;      // Arpg.Rift.EpicChance
        float riftEpicStepPct = 3.0f;       // Arpg.Rift.EpicChancePerLevel
        float riftEpicCapPct = 60.0f;       // Arpg.Rift.EpicChanceCap
        uint32_t riftGoldPerLevel = 50;     // Arpg.Rift.GoldPerLevel (copper x rift level x character level)
        uint32_t riftParagonXpPerLevel = 40000; // Arpg.Rift.ParagonXpPerLevel
        float riftCharmPct = 20.0f;         // Arpg.Rift.CharmChance
        float riftCharmStepPct = 2.0f;      // Arpg.Rift.CharmChancePerLevel
        int riftUniqueCharmLevel = 10;      // Arpg.Rift.UniqueCharmLevel
        float riftUniqueCharmPct = 10.0f;   // Arpg.Rift.UniqueCharmChance

        // Stacks + companion class trainer (change m9-stacks-trainer)
        int stackMax = 999;                 // Arpg.Stacks.Max (every stackable item stacks to this; 0 = stock sizes)
        bool companionTrainer = true;       // Arpg.Companion.Trainer (class trainer page on the companion)
        uint32_t dualSpecCost = 0;          // Arpg.Companion.DualSpecCost (copper; stock trainers ask 10 g; owner: free)
        uint32_t healProcCooldownMs = 500;  // Arpg.Affix.HealProcCooldown (ms per single-target heal proc effect)
        uint32_t healNovaCooldownMs = 1000; // Arpg.Affix.HealNovaCooldown (ms per area heal proc effect)
        int specDropPct = 65;               // Arpg.Loot.SpecDropPct (gear drops swapped to your spec's main stat + class armour)
        int classDropPct = 25;              // Arpg.Loot.ClassDropPct (... to another spec's main stat of your class; rest as dropped)
        bool gatherAnySkill = true;         // Arpg.Gather.AnySkill (herbs / ore / fishing at any skill: below = no loot, skill-up)
        bool gatherNoFail = true;           // Arpg.Gather.NoFail (m10d: skinning never fails with "try again")
        // Workstations on the fly (m11e-workstations)
        bool stationsEnabled = true;        // Arpg.Stations.Enable (companion sets up forges / anvils / fires next to you)
        uint32_t stationIdleS = 300;        // Arpg.Stations.IdleSeconds (a station goes after this long without a craft that needs it)
        float stationDistance = 4.0f;       // Arpg.Stations.Distance (yards in front of the player)
        bool stationTools = true;           // Arpg.Stations.Tools (companion hands out missing profession tools)
        bool hotfixFreshOnLogin = false;    // Arpg.Hotfix.FreshOnLogin (m11f: login list dated at login; restarts the slow client fetch)
        bool hotfixPushOnLogin = true;      // Arpg.Hotfix.PushOnLogin (m11f: our item records sent to the client at login, unasked)
        uint32_t hotfixPushFromEntry = 700000; // Arpg.Hotfix.PushFromEntry (items with this id or higher)
        // Vows (m17-vows)
        bool vowsEnabled = true;            // Arpg.Vow.Enable
        uint32_t vowMinLevel = 20;          // Arpg.Vow.MinLevel (first slot)
        uint32_t vowSecondSlotLevel = 80;   // Arpg.Vow.SecondSlotLevel (0 = no second slot)
        uint32_t vowSwitchCooldownS = 0;    // Arpg.Vow.SwitchCooldown (seconds between changes of one slot; owner: 0 while testing)
        uint32_t vowReminderS = 60;         // Arpg.Vow.ReminderSeconds (companion reminds about an empty Vow slot; 0 = off)
        int materialMultMin = 2;            // Arpg.Loot.MaterialMultMin (trade goods in loot x min..max, rolled per stack)
        int materialMultMax = 4;            // Arpg.Loot.MaterialMultMax
        bool dkLevelOne = true;             // Arpg.DeathKnight.LevelOne (m15: DK spell levels, plate at 40, quest skip, outfit)
        int nextTierMin = 1;                // Arpg.Gather.NextTierMin (m10b: next tier's material from a gather / skin)
        int nextTierMax = 4;                // Arpg.Gather.NextTierMax (0 = off)
        uint32_t craftYellowExtend = 25;    // Arpg.Craft.YellowExtend (recipes stay yellow this many skill points longer)
        uint32_t craftGreyExtend = 50;      // Arpg.Craft.GreyExtend (... and turn grey this many later)
        bool freeRespec = true;             // Arpg.Companion.FreeRespec (companion resets spec / talents at no cost, any number of times)
        bool allowClientAbandon = false;    // Arpg.Professions.AllowClientAbandon (0 = the client's abandon is refused)
        bool companionProfessions = true;   // Arpg.Companion.ProfessionTrainer (companion "Professions": trainers per profession)
        bool recipeShop = true;             // Arpg.Companion.RecipeShop (reputation / token recipes for gold per profession)
        float specialMaxHealthMod = 10.0f;  // Arpg.Superunique.MaxHealthMod (template Health_mod cap for Superuniques/Champions; 0 = off)
        uint32_t professionCost = 10;       // Arpg.Companion.ProfessionCost (copper for an Apprentice rank, as trainers)
        uint32_t professionLevel = 5;       // Arpg.Companion.ProfessionLevel

        // Champion camps (change m9-champion-camps)
        bool campsEnabled = true;           // Arpg.Champion.Camps (one Champion per square with enough monsters)
        float campSize = 100.0f;            // Arpg.Champion.CampSize (yards)
        int campMin = 4;                    // Arpg.Champion.CampMin (eligible monsters a square needs)
        uint32_t campRespawnS = 600;        // Arpg.Champion.CampRespawn (seconds after the last Champion is gone)

        // Superunique squares (change m10-superunique-squares): one Superunique per square of this size you are in
        float suSquareSize = 400.0f;        // Arpg.Superunique.SquareSize (yards; 0 = off, only the per-zone ones)
        uint32_t suSquareRespawnS = 600;    // Arpg.Superunique.SquareRespawn (seconds after its Superunique is gone)
        uint32_t suSquareLeaveS = 120;      // Arpg.Superunique.SquareLeave (despawn after this long with nobody near)

        // Unique alert (change m10-unique-alert): ArpgUI banner when a Superunique / goblin is near
        float uniqueAlertRange = 100.0f;    // Arpg.Superunique.AlertRange (yards; 0 = off)
        float uniqueLeaveRange = 350.0f;    // Arpg.Superunique.AlertLeaveRange (farther: removed from the ArpgUI queue)

        // Quest loot (change m10-quest-loot)
        bool questBlankRewards = true;      // Arpg.Quest.BlankRewards (a gear reward becomes its blank at your level)
        bool questChainRewards = true;      // Arpg.Quest.ChainRewards (m14: a 3+ chain end gives a scaled blue/epic blank)
        bool noBinding = true;              // Arpg.Items.NoBinding (no soulbound: BoP/BoE/BoU items do not bind)
        bool accountProfessions = true;     // Arpg.Professions.AccountWide (professions shared by an account's characters)

        // Workbench (change m11-crafting, Core/Workbench)
        int wbBaseMaterials = 6;            // Arpg.Workbench.BaseMaterials (green)
        int wbBlueMult = 3;                 // Arpg.Workbench.BlueMult
        int wbEpicMultAt60 = 8;             // Arpg.Workbench.EpicMultAt60
        int wbEpicMultAt90 = 15;            // Arpg.Workbench.EpicMultAt90
        int wbEpicFromBracket = 60;         // Arpg.Workbench.EpicFromBracket
        uint32_t wbCopperPerLevel = 500;    // Arpg.Workbench.CopperPerLevel
        int wbBlueCatalysts = 3;            // Arpg.Workbench.BlueCatalysts (m11c)
        int wbEpicCatalysts = 5;            // Arpg.Workbench.EpicCatalysts
        int wbEssenceGreen = 0;             // Arpg.Workbench.EssenceGreen (Salvaged Essence per 10 levels of the bracket)
        int wbEssenceBlue = 5;              // Arpg.Workbench.EssenceBlue
        int wbEssenceEpic = 15;             // Arpg.Workbench.EssenceEpic

        // Enchanting Imbue (change m11-crafting, Loot/Imbue)
        int imbueRerollSkill = 150;         // Arpg.Imbue.RerollSkill (+ RerollEssences essences + a Lesser Catalyst)
        int imbueRaiseSkill = 300;          // Arpg.Imbue.RaiseSkill (+ a Greater Catalyst)
        int imbueAddSkill = 450;            // Arpg.Imbue.AddSkill (+ a Grand Catalyst)
        int imbueRerollEssences = 5;        // Arpg.Imbue.RerollEssences

        // Superunique ground mechanics (change m13-superunique-mechanics, Monsters/Mechanics)
        bool mechEnabled = true;            // Arpg.Mechanic.Enabled
        uint32_t mechCastMs = 5000;         // Arpg.Mechanic.CastMs (cast bar + countdown)
        int mechCastBaseLevel = 10;         // Arpg.Mechanic.CastBaseLevel (CastMs up to this level ...)
        uint32_t mechCastStepMs = 200;      // Arpg.Mechanic.CastStepMs (... then this much shorter ...)
        int mechCastStepLevels = 10;        // Arpg.Mechanic.CastStepLevels (... every this many levels)
        uint32_t mechCastMinMs = 1500;      // Arpg.Mechanic.CastMinMs
        uint32_t mechFirstMinMs = 4000;     // Arpg.Mechanic.FirstMinMs / FirstMaxMs: first cast after the fight starts
        uint32_t mechFirstMaxMs = 8000;
        uint32_t mechEveryMinMs = 10000;    // Arpg.Mechanic.EveryMinMs / EveryMaxMs: between two casts of one Superunique
        uint32_t mechEveryMaxMs = 15000;
        int mechHitPct = 90;                // Arpg.Mechanic.HitPct (% of current health)
        int mechCompanionPct = 50;          // Arpg.Mechanic.CompanionPct (% of the hit the loot companion takes)
        int mechHitZonePct = 95;            // Arpg.Mechanic.HitZonePct (damage circle radius vs the drawn one)
        uint32_t mechArtSpell = 61882;      // Arpg.Mechanic.ArtSpell (Earthquake ground art)
        uint32_t mechBoomSmall = 60081;     // Arpg.Mechanic.BoomSmall (explosion on circles below BoomSmallBelow yd)
        uint32_t mechBoomBig = 46419;       // Arpg.Mechanic.BoomBig
        float mechBoomSmallBelow = 4.0f;    // Arpg.Mechanic.BoomSmallBelow (radius, yd)
        uint32_t mechCarrierInterrupt = 24995;  // Arpg.Mechanic.CarrierInterruptible ("Pyroblast", dummy, interruptible)
        uint32_t mechCarrierSolid = 25150;  // Arpg.Mechanic.CarrierSolid ("Molten Rain", dummy, not interruptible)
        uint32_t mechStunCapMs = 2000;      // Arpg.Mechanic.StunCapMs
        int mechStunLevel = 60;             // Arpg.Mechanic.StunLevel (player level for the 5th, stun skill)
        float mechRange = 40.0f;            // Arpg.Mechanic.Range (the player must be this close)

        void Load(Core::ConfigFile const& f)
        {
            auto pos = [](float v) { return std::max(0.0f, v); };
            charmsEnabled = f.GetBool("Arpg.Charms.Enabled", true);
            charmsGrantPouch = f.GetBool("Arpg.Charms.GrantPouch", true);
            charmDrop[0] = pos(f.GetFloat("Arpg.Charms.DropNormal", 0.3f));
            charmDrop[1] = pos(f.GetFloat("Arpg.Charms.DropElite", 1.5f));
            charmDrop[2] = pos(f.GetFloat("Arpg.Charms.DropChampion", 6.0f));
            charmDrop[3] = pos(f.GetFloat("Arpg.Charms.DropSuperunique", 20.0f));
            charmDrop[4] = pos(f.GetFloat("Arpg.Charms.DropBoss", 12.0f));
            charmWeight[0] = std::max(0, f.GetInt("Arpg.Charms.WeightSmall", 70));
            charmWeight[1] = std::max(0, f.GetInt("Arpg.Charms.WeightLarge", 25));
            charmWeight[2] = std::max(0, f.GetInt("Arpg.Charms.WeightGrand", 5));
            charmUniqueSuperuniquePct = pos(f.GetFloat("Arpg.Charms.UniqueSuperunique", 2.0f));
            charmScanMs = uint32_t(std::max(200, f.GetInt("Arpg.Charms.ScanMs", 1000)));

            shrineEnabled = f.GetBool("Arpg.Shrine.Enabled", true);
            shrineKillChancePct = pos(f.GetFloat("Arpg.Shrine.KillChance", 1.0f));
            shrineCooldownS = uint32_t(std::max(0, f.GetInt("Arpg.Shrine.Cooldown", 240)));
            shrineLifetimeS = uint32_t(std::max(5, f.GetInt("Arpg.Shrine.Lifetime", 180)));
            shrineInDungeons = f.GetBool("Arpg.Shrine.InDungeons", true);
            shrineGroupRange = std::max(0.0f, f.GetFloat("Arpg.Shrine.GroupRange", 40.0f));
            shrineScale = std::clamp(f.GetFloat("Arpg.Shrine.Scale", 0.0f), 0.0f, 5.0f);

            goblinEnabled = f.GetBool("Arpg.Goblin.Enabled", true);
            goblinKillChancePct = pos(f.GetFloat("Arpg.Goblin.KillChance", 0.4f));
            goblinCooldownS = uint32_t(std::max(0, f.GetInt("Arpg.Goblin.Cooldown", 600)));
            goblinEscapeS = uint32_t(std::max(1, f.GetInt("Arpg.Goblin.EscapeSeconds", 30)));
            goblinLifetimeS = uint32_t(std::max(5, f.GetInt("Arpg.Goblin.Lifetime", 180)));
            goblinHealthMult = std::max(0.1f, f.GetFloat("Arpg.Goblin.HealthMult", 8.0f));
            goblinGoldPerLevel = uint32_t(std::max(0, f.GetInt("Arpg.Goblin.GoldPerLevel", 3000)));
            goblinItems = std::clamp(f.GetInt("Arpg.Goblin.Items", 4), 0, 12);
            goblinBluePct = pos(f.GetFloat("Arpg.Goblin.BlueChance", 50.0f));
            goblinEpicPct = pos(f.GetFloat("Arpg.Goblin.EpicChance", 10.0f));
            goblinEssences = std::clamp(f.GetInt("Arpg.Goblin.Essences", 6), 0, 200);
            goblinCatalystPct = pos(f.GetFloat("Arpg.Goblin.CatalystChance", 25.0f));
            goblinCharmPct = pos(f.GetFloat("Arpg.Goblin.CharmChance", 35.0f));
            goblinUniqueCharmPct = pos(f.GetFloat("Arpg.Goblin.UniqueCharmChance", 5.0f));

            riftEnabled = f.GetBool("Arpg.Rift.Enabled", true);
            riftHealthGrowth = std::max(1.0f, f.GetFloat("Arpg.Rift.HealthGrowth", 1.10f));
            riftDamageGrowth = std::max(1.0f, f.GetFloat("Arpg.Rift.DamageGrowth", 1.07f));
            riftAffixLevel = std::max(1, f.GetInt("Arpg.Rift.AffixLevel", 2));
            riftDefaultParMin = uint32_t(std::max(1, f.GetInt("Arpg.Rift.DefaultParMinutes", 25)));
            riftDeathPenaltyS = uint32_t(std::max(0, f.GetInt("Arpg.Rift.DeathPenalty", 10)));
            riftRewardItems = std::clamp(f.GetInt("Arpg.Rift.RewardItems", 2), 0, 20);
            riftRewardItemsMax = std::clamp(f.GetInt("Arpg.Rift.RewardItemsMax", 8), 1, 20);
            riftEpicBasePct = pos(f.GetFloat("Arpg.Rift.EpicChance", 10.0f));
            riftEpicStepPct = pos(f.GetFloat("Arpg.Rift.EpicChancePerLevel", 3.0f));
            riftEpicCapPct = pos(f.GetFloat("Arpg.Rift.EpicChanceCap", 60.0f));
            riftGoldPerLevel = uint32_t(std::max(0, f.GetInt("Arpg.Rift.GoldPerLevel", 50)));
            riftParagonXpPerLevel = uint32_t(std::max(0, f.GetInt("Arpg.Rift.ParagonXpPerLevel", 40000)));
            riftCharmPct = pos(f.GetFloat("Arpg.Rift.CharmChance", 20.0f));
            riftCharmStepPct = pos(f.GetFloat("Arpg.Rift.CharmChancePerLevel", 2.0f));
            riftUniqueCharmLevel = std::max(1, f.GetInt("Arpg.Rift.UniqueCharmLevel", 10));
            riftUniqueCharmPct = pos(f.GetFloat("Arpg.Rift.UniqueCharmChance", 10.0f));

            stackMax = std::clamp(f.GetInt("Arpg.Stacks.Max", 999), 0, 100000);
            companionTrainer = f.GetBool("Arpg.Companion.Trainer", true);
            dualSpecCost = uint32_t(std::max(0, f.GetInt("Arpg.Companion.DualSpecCost", 0)));
            freeRespec = f.GetBool("Arpg.Companion.FreeRespec", true);
            gatherAnySkill = f.GetBool("Arpg.Gather.AnySkill", true);
            gatherNoFail = f.GetBool("Arpg.Gather.NoFail", true);
            stationsEnabled = f.GetBool("Arpg.Stations.Enable", true);
            stationIdleS = uint32_t(std::max(10, f.GetInt("Arpg.Stations.IdleSeconds", 300)));
            stationDistance = std::min(10.0f, std::max(1.5f, f.GetFloat("Arpg.Stations.Distance", 4.0f)));
            stationTools = f.GetBool("Arpg.Stations.Tools", true);
            hotfixFreshOnLogin = f.GetBool("Arpg.Hotfix.FreshOnLogin", false);
            hotfixPushOnLogin = f.GetBool("Arpg.Hotfix.PushOnLogin", true);
            hotfixPushFromEntry = uint32_t(std::max(1, f.GetInt("Arpg.Hotfix.PushFromEntry", 700000)));
            vowsEnabled = f.GetBool("Arpg.Vow.Enable", true);
            vowMinLevel = uint32_t(std::max(1, f.GetInt("Arpg.Vow.MinLevel", 20)));
            vowSecondSlotLevel = uint32_t(std::max(0, f.GetInt("Arpg.Vow.SecondSlotLevel", 80)));
            vowSwitchCooldownS = uint32_t(std::max(0, f.GetInt("Arpg.Vow.SwitchCooldown", 0)));
            vowReminderS = uint32_t(std::max(0, f.GetInt("Arpg.Vow.ReminderSeconds", 60)));
            materialMultMin = std::clamp(f.GetInt("Arpg.Loot.MaterialMultMin", 2), 1, 20);
            materialMultMax = std::clamp(f.GetInt("Arpg.Loot.MaterialMultMax", 4), materialMultMin, 20);
            dkLevelOne = f.GetBool("Arpg.DeathKnight.LevelOne", true);
            nextTierMin = std::clamp(f.GetInt("Arpg.Gather.NextTierMin", 1), 1, 50);
            nextTierMax = std::clamp(f.GetInt("Arpg.Gather.NextTierMax", 4), 0, 50);
            craftYellowExtend = uint32_t(std::clamp(f.GetInt("Arpg.Craft.YellowExtend", 25), 0, 600));
            craftGreyExtend = uint32_t(std::clamp(f.GetInt("Arpg.Craft.GreyExtend", 50), 0, 600));
            specDropPct = std::clamp(f.GetInt("Arpg.Loot.SpecDropPct", 65), 0, 100);
            classDropPct = std::clamp(f.GetInt("Arpg.Loot.ClassDropPct", 25), 0, 100 - specDropPct);
            healProcCooldownMs = uint32_t(std::max(0, f.GetInt("Arpg.Affix.HealProcCooldown", 500)));
            healNovaCooldownMs = uint32_t(std::max(0, f.GetInt("Arpg.Affix.HealNovaCooldown", 1000)));
            allowClientAbandon = f.GetBool("Arpg.Professions.AllowClientAbandon", false);
            companionProfessions = f.GetBool("Arpg.Companion.ProfessionTrainer", true);
            recipeShop = f.GetBool("Arpg.Companion.RecipeShop", true);
            specialMaxHealthMod = std::max(0.0f, f.GetFloat("Arpg.Superunique.MaxHealthMod", 10.0f));
            professionCost = uint32_t(std::max(0, f.GetInt("Arpg.Companion.ProfessionCost", 10)));
            professionLevel = uint32_t(std::clamp(f.GetInt("Arpg.Companion.ProfessionLevel", 5), 1, 90));

            campsEnabled = f.GetBool("Arpg.Champion.Camps", true);
            campSize = std::clamp(f.GetFloat("Arpg.Champion.CampSize", 100.0f), 20.0f, 1000.0f);
            campMin = std::clamp(f.GetInt("Arpg.Champion.CampMin", 4), 1, 100);
            campRespawnS = uint32_t(std::max(0, f.GetInt("Arpg.Champion.CampRespawn", 600)));
            suSquareSize = f.GetFloat("Arpg.Superunique.SquareSize", 400.0f);
            suSquareSize = suSquareSize <= 0.0f ? 0.0f : std::clamp(suSquareSize, 100.0f, 3000.0f);
            suSquareRespawnS = uint32_t(std::max(0, f.GetInt("Arpg.Superunique.SquareRespawn", 600)));
            suSquareLeaveS = uint32_t(std::max(10, f.GetInt("Arpg.Superunique.SquareLeave", 120)));
            questBlankRewards = f.GetBool("Arpg.Quest.BlankRewards", true);
            questChainRewards = f.GetBool("Arpg.Quest.ChainRewards", true);
            noBinding = f.GetBool("Arpg.Items.NoBinding", true);
            accountProfessions = f.GetBool("Arpg.Professions.AccountWide", true);
            wbBaseMaterials = std::clamp(f.GetInt("Arpg.Workbench.BaseMaterials", 6), 1, 200);
            wbBlueMult = std::clamp(f.GetInt("Arpg.Workbench.BlueMult", 3), 1, 50);
            wbEpicMultAt60 = std::clamp(f.GetInt("Arpg.Workbench.EpicMultAt60", 8), 1, 100);
            wbEpicMultAt90 = std::clamp(f.GetInt("Arpg.Workbench.EpicMultAt90", 15), 1, 100);
            wbEpicFromBracket = std::clamp(f.GetInt("Arpg.Workbench.EpicFromBracket", 60), 10, 90);
            wbCopperPerLevel = uint32_t(std::max(0, f.GetInt("Arpg.Workbench.CopperPerLevel", 500)));
            wbBlueCatalysts = std::clamp(f.GetInt("Arpg.Workbench.BlueCatalysts", 3), 1, 50);
            wbEpicCatalysts = std::clamp(f.GetInt("Arpg.Workbench.EpicCatalysts", 5), 1, 50);
            wbEssenceGreen = std::clamp(f.GetInt("Arpg.Workbench.EssenceGreen", 0), 0, 1000);
            wbEssenceBlue = std::clamp(f.GetInt("Arpg.Workbench.EssenceBlue", 5), 0, 1000);
            wbEssenceEpic = std::clamp(f.GetInt("Arpg.Workbench.EssenceEpic", 15), 0, 1000);
            imbueRerollSkill = std::clamp(f.GetInt("Arpg.Imbue.RerollSkill", 150), 0, 600);
            imbueRaiseSkill = std::clamp(f.GetInt("Arpg.Imbue.RaiseSkill", 300), 0, 600);
            imbueAddSkill = std::clamp(f.GetInt("Arpg.Imbue.AddSkill", 450), 0, 600);
            imbueRerollEssences = std::clamp(f.GetInt("Arpg.Imbue.RerollEssences", 5), 0, 999);
            mechEnabled = f.GetBool("Arpg.Mechanic.Enabled", true);
            mechCastMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.CastMs", 5000), 1000, 15000));
            mechCastBaseLevel = std::clamp(f.GetInt("Arpg.Mechanic.CastBaseLevel", 10), 1, 100);
            mechCastStepMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.CastStepMs", 200), 0, 5000));
            mechCastStepLevels = std::clamp(f.GetInt("Arpg.Mechanic.CastStepLevels", 10), 1, 100);
            mechCastMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.CastMinMs", 1500), 500, 15000));
            mechFirstMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.FirstMinMs", 4000), 0, 600000));
            mechFirstMaxMs = std::max(mechFirstMinMs, uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.FirstMaxMs", 8000), 0, 600000)));
            mechEveryMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.EveryMinMs", 10000), 2000, 600000));
            mechEveryMaxMs = std::max(mechEveryMinMs, uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.EveryMaxMs", 15000), 2000, 600000)));
            mechHitPct = std::clamp(f.GetInt("Arpg.Mechanic.HitPct", 90), 0, 100);
            mechCompanionPct = std::clamp(f.GetInt("Arpg.Mechanic.CompanionPct", 50), 0, 100);
            mechHitZonePct = std::clamp(f.GetInt("Arpg.Mechanic.HitZonePct", 95), 50, 100);
            mechArtSpell = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.ArtSpell", 61882)));
            mechBoomSmall = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.BoomSmall", 60081)));
            mechBoomBig = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.BoomBig", 46419)));
            mechBoomSmallBelow = std::max(0.0f, f.GetFloat("Arpg.Mechanic.BoomSmallBelow", 4.0f));
            mechCarrierInterrupt = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.CarrierInterruptible", 24995)));
            mechCarrierSolid = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.CarrierSolid", 25150)));
            mechStunCapMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.StunCapMs", 2000), 0, 10000));
            mechStunLevel = std::clamp(f.GetInt("Arpg.Mechanic.StunLevel", 60), 1, 100);
            mechRange = std::clamp(f.GetFloat("Arpg.Mechanic.Range", 40.0f), 5.0f, 100.0f);
            uniqueAlertRange = std::clamp(f.GetFloat("Arpg.Superunique.AlertRange", 100.0f), 0.0f, 500.0f);
            uniqueLeaveRange = std::clamp(f.GetFloat("Arpg.Superunique.AlertLeaveRange", 350.0f), uniqueAlertRange, 2000.0f);
        }

        static bool KnownKey(std::string const& key)
        {
            for (char const* p : { "Arpg.Charms.", "Arpg.Shrine.", "Arpg.Goblin.", "Arpg.Rift.", "Arpg.Stacks.",
                                  "Arpg.Companion.Trainer", "Arpg.Companion.DualSpecCost", "Arpg.Professions.AllowClientAbandon",
                                  "Arpg.Companion.ProfessionCost", "Arpg.Companion.ProfessionLevel", "Arpg.Champion.Camp",
                                  "Arpg.Companion.ProfessionTrainer", "Arpg.Companion.RecipeShop",
                                  "Arpg.Superunique.MaxHealthMod", "Arpg.Superunique.Square", "Arpg.Quest.", "Arpg.Items.NoBinding", "Arpg.Professions.AccountWide", "Arpg.Workbench.", "Arpg.Imbue.", "Arpg.Mechanic.", "Arpg.Superunique.AlertRange", "Arpg.Superunique.AlertLeaveRange",
                                  "Arpg.Companion.FreeRespec", "Arpg.Stations.", "Arpg.Hotfix.", "Arpg.Vow.",
                                  "Arpg.Affix.HealProcCooldown", "Arpg.Affix.HealNovaCooldown",
                                  "Arpg.Loot.SpecDropPct", "Arpg.Loot.ClassDropPct",
                                  "Arpg.Gather.AnySkill", "Arpg.Gather.NextTier", "Arpg.DeathKnight.", "Arpg.Loot.MaterialMultMin", "Arpg.Loot.MaterialMultMax",
                                  "Arpg.Craft.YellowExtend", "Arpg.Craft.GreyExtend" })
                if (key.rfind(p, 0) == 0)
                    return true;
            return false;
        }
    };
}

#endif
