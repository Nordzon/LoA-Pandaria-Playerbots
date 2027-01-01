// Tunables of charms, shrines, Treasure Goblins and rifts (changes m9-*). Read from arpg.conf by ArpgConfig::Apply; every key
// starting with Arpg.Charms. / Arpg.Shrine. / Arpg.Goblin. / Arpg.Rift. is accepted by ".arpg config set".
#ifndef ARPG_M9SETTINGS_H
#define ARPG_M9SETTINGS_H

#include <string>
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

        // The Gauntlet (m83)
        bool gauntletEnabled = true;        // Arpg.Gauntlet.Enabled
        int gauntletMinLevel = 10;          // Arpg.Gauntlet.MinLevel
        int gauntletLevelRange = 2;         // Arpg.Gauntlet.LevelRange (zones this many levels off still count as the character's own)
        uint32_t gauntletPauseS = 10;       // Arpg.Gauntlet.PauseSeconds (between a kill and the next opponent)
        uint32_t gauntletReviveS = 8;       // Arpg.Gauntlet.ReviveSeconds
        uint32_t gauntletResumeMin = 60;    // Arpg.Gauntlet.ResumeMinutes (an unfinished run nobody is in ends after this)
        float gauntletXpCapPct = 50.0f;     // Arpg.Gauntlet.XpCapPct (% of a level per run, 0 = no cap)
        float gauntletXpMinPct = 10.0f;     // Arpg.Gauntlet.XpMinPct (the finishing bonus lifts a run to this)
        int gauntletNodes = 15;             // Arpg.Gauntlet.Nodes (ore + herb nodes per run)
        bool gauntletFinishPurple = true;   // Arpg.Gauntlet.FinishPurple
        int gauntletFinishUniqueRolls = 1;  // Arpg.Gauntlet.FinishUniqueRolls (extra ones on the last opponent)
        bool gauntletPartyHealth = true;    // Arpg.Gauntlet.PartyHealth (more health with more players, like a dungeon)
        float gauntletMaxHeight = 6.0f;     // Arpg.Gauntlet.MaxHeight (yards; taller opponents are made smaller, 0 = never)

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
        uint32_t procGlobalCooldownMs = 1000; // Arpg.Proc.GlobalCooldownMs (m24: after any proc, none for this long; 0 = none)
        int procDamageVariancePct = 10;     // Arpg.Proc.DamageVariancePct (m24: damage roll = rank damage +- this %)
        int specDropPct = 65;               // Arpg.Loot.SpecDropPct (gear drops swapped to your spec's main stat + class armour)
        int classDropPct = 25;              // Arpg.Loot.ClassDropPct (... to another spec's main stat of your class; rest as dropped)
        bool itemLockEnabled = true;        // Arpg.ItemLock.Enabled (m26: locked items can't be sold / destroyed / salvaged ...)
        bool disenchantAnySkill = true;     // Arpg.Disenchant.AnySkill (m25: below the requirement = your skill's materials)
        bool disenchantAlwaysSkillUp = true; // Arpg.Disenchant.AlwaysSkillUp (m25: every disenchant gives the crafting skill-up)
        bool gatherAnySkill = true;         // Arpg.Gather.AnySkill (herbs / ore / fishing at any skill: below = no loot, skill-up)
        bool gatherNoFail = true;           // Arpg.Gather.NoFail (m10d: skinning never fails with "try again")
        bool questTalkOnHello = true;       // Arpg.Quest.TalkOnHello (q4 pass 6: opening an NPC = "speak to" credit)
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
        uint32_t vowRollDurationPct = 50;   // Arpg.Vow.RollDurationPct (Tumbler: a non-Monk's Roll lasts this % of the Monk's)
        int32_t vowRollSpeedPct = 40;       // Arpg.Vow.RollSpeedPct (Tumbler's Burst after a roll)
        uint32_t vowRollSpeedS = 3;         // Arpg.Vow.RollSpeedSeconds
        uint32_t vowWardenCcPct = 50;       // Arpg.Vow.WardenCcPct (Warden: stuns / roots / snares / fears you cast last this % longer)
        uint32_t vowShackleS = 3;           // Arpg.Vow.ShackleSeconds (Warden's Shackle = Hammer of Justice for non-Paladins)
        int32_t vowReaverSplashPct = 35;    // Arpg.Vow.ReaverSplashPct (share of a weapon hit splashed around the target)
        int32_t vowReaverMainPct = 85;      // Arpg.Vow.ReaverMainPct (what the main target still takes)
        float vowReaverRadius = 5.0f;       // Arpg.Vow.ReaverRadius
        uint32_t vowReaverMaxTargets = 5;   // Arpg.Vow.ReaverMaxTargets
        float vowGunslingerRange = 8.0f;    // Arpg.Vow.GunslingerRange (yd: shots fired with a melee weapon reach this far; 0 = normal range)
        int32_t vowChainPct = 40;           // Arpg.Vow.ChainPct (Volley / Arcing: share of the hit on the second enemy)
        float vowChainRadius = 10.0f;       // Arpg.Vow.ChainRadius
        int32_t vowExecuteBelowPct = 30;    // Arpg.Vow.ExecuteBelowPct (target health %)
        int32_t vowExecuteBonusPct = 30;    // Arpg.Vow.ExecuteBonusPct (damage change below)
        int32_t vowExecuteAbovePct = -15;   // Arpg.Vow.ExecuteAbovePct (damage change above)
        int32_t vowPyrePct = 35;            // Arpg.Vow.PyrePct (share of a crit exploding around the target)
        float vowPyreRadius = 8.0f;         // Arpg.Vow.PyreRadius
        int32_t vowMomentumStepPct = 5;     // Arpg.Vow.MomentumStepPct (per second moving)
        int32_t vowMomentumMaxStacks = 5;   // Arpg.Vow.MomentumMaxStacks
        uint32_t vowMomentumStillMs = 2000; // Arpg.Vow.MomentumStillMs (standing still this long drops the stacks)
        int32_t vowMomentumStillPct = -10;  // Arpg.Vow.MomentumStillPct (damage change while standing still)
        int32_t vowPackleaderPct = 50;      // Arpg.Vow.PackleaderPct (pet / guardian / totem damage)
        uint32_t vowEchoChance = 15;        // Arpg.Vow.EchoChance (percent)
        int32_t vowEchoPct = 50;            // Arpg.Vow.EchoPct (share of the spell's damage)
        int32_t vowPhalanxPct = 50;         // Arpg.Vow.PhalanxPct (share of the blocked damage struck back)
        int32_t vowMartyrOtherPct = 30;     // Arpg.Vow.MartyrOtherPct (healing on others)
        int32_t vowMartyrSelfPct = -50;     // Arpg.Vow.MartyrSelfPct (healing on yourself)
        int32_t vowSanctuaryPct = 25;       // Arpg.Vow.SanctuaryPct (share for allies near the healed one)
        float vowSanctuaryRadius = 8.0f;    // Arpg.Vow.SanctuaryRadius
        int32_t vowOverflowMaxPct = 30;     // Arpg.Vow.OverflowMaxPct (shield cap, % of the target's max health)
        uint32_t vowGuardianCooldownS = 120;// Arpg.Vow.GuardianCooldown (seconds)
        int32_t vowGuardianSavePct = 20;    // Arpg.Vow.GuardianSavePct (health left after a save)
        uint32_t vowFieldMedicCooldownS = 10;// Arpg.Vow.FieldMedicCooldown (seconds between instant heals)
        int32_t vowWitherDotPct = 40;       // Arpg.Vow.WitherDotPct (DoT ticks)
        int32_t vowWitherDirectPct = -30;   // Arpg.Vow.WitherDirectPct (direct hits)
        int32_t vowLingerPct = 50;          // Arpg.Vow.LingerPct (DoT duration +)
        int32_t vowContagionPct = 20;       // Arpg.Vow.ContagionPct (tick splash)
        float vowContagionRadius = 5.0f;    // Arpg.Vow.ContagionRadius
        int32_t vowContagionDurationPct = -20; // Arpg.Vow.ContagionDurationPct (DoT duration change)
        // m17b-vows-more: the ten mechanic Vows + Blood Magic
        int32_t vowSalvoPct = 40;           // Arpg.Vow.SalvoPct (Opening Salvo: damage to an enemy just after your first hit on it)
        uint32_t vowSalvoMs = 5000;         // Arpg.Vow.SalvoMs (how long that window lasts)
        int32_t vowSalvoAfterPct = -10;     // Arpg.Vow.SalvoAfterPct (damage to it afterwards)
        int32_t vowOverdrivePct = 30;       // Arpg.Vow.OverdrivePct (rage / energy / focus / runic power gained, rune refresh speed)
        int32_t vowRavenousHealPct = 8;     // Arpg.Vow.RavenousHealPct (of max health, per kill)
        int32_t vowRavenousPowerPct = 15;   // Arpg.Vow.RavenousPowerPct (of max main resource, per kill)
        int32_t vowSoulbondPetPct = 60;     // Arpg.Vow.SoulbondPetPct (less damage taken by your pets / guardians)
        int32_t vowSoulbondSharePct = 30;   // Arpg.Vow.SoulbondSharePct (of the original hit, dealt to you instead)
        uint32_t vowRestlessMs = 3000;      // Arpg.Vow.RestlessMs (cooldown taken off per kill)
        uint32_t vowRestlessMinMs = 30000;  // Arpg.Vow.RestlessMinCooldownMs (only cooldowns at least this long)
        int32_t vowChainReactionPct = 20;   // Arpg.Vow.ChainReactionPct (share of the killing blow, plus the overkill)
        float vowChainReactionRadius = 10.0f; // Arpg.Vow.ChainReactionRadius
        int32_t vowChainReactionElitePct = -10; // Arpg.Vow.ChainReactionElitePct (damage change against elites and bosses)
        uint32_t vowPurifierMs = 8000;      // Arpg.Vow.PurifierMs (one harmful effect removed this often)
        // Bodyguard Vow (owner 2026-12-06): a Voidwalker-like follower, Arpg.Vow.Bodyguard*
        uint32_t vowBodyguardEntry = 1000011;   // BodyguardEntry (creature)
        int vowBodyguardHealthPct = 100;        // BodyguardHealthPct (% of the owner's maximum health)
        int vowBodyguardDamagePct = 100;        // BodyguardDamagePct (% of a normal creature's melee damage at the owner's level)
        int vowBodyguardArmorPct = 200;         // BodyguardArmorPct (% of a normal creature's armor at that level)
        uint32_t vowBodyguardTauntSpell = 17735;  // BodyguardTauntSpell (Suffering)
        uint32_t vowBodyguardTauntCdMs = 8000;    // BodyguardTauntCdMs
        float vowBodyguardTauntRange = 30.0f;     // BodyguardTauntRange (enemies on the owner / group within this of it)
        uint32_t vowBodyguardStrikeSpell = 3716;  // BodyguardStrikeSpell (Torment)
        uint32_t vowBodyguardStrikeCdMs = 3000;   // BodyguardStrikeCdMs
        int vowBodyguardStrikeEnergy = 40;        // BodyguardStrikeEnergy (energy per strike, 100 max)
        int vowBodyguardStrikePct = 200;          // BodyguardStrikePct (strike damage, % of its melee hit)
        int vowBodyguardEnergyPerSec = 10;        // BodyguardEnergyPerSec
        uint32_t vowBodyguardRespawnMs = 0;       // BodyguardRespawnMs (back by itself after dying; 0 = only Summon Bodyguard, owner 2026-12-07)
        int vowBodyguardSummonCostPct = 30;       // BodyguardSummonCostPct (Summon Bodyguard costs this % of the main resource)
        // Mender Vow (owner 2026-12-11): a ranged healer follower (bolt, one DoT, one big heal) on its own mana, Arpg.Vow.Mender*
        uint32_t vowMenderEntry = 1000012;        // MenderEntry (creature)
        int vowMenderHealthPct = 60;              // MenderHealthPct (% of the owner's maximum health)
        int vowMenderArmorPct = 100;              // MenderArmorPct (% of a normal creature's armor at that level)
        float vowMenderRange = 28.0f;             // MenderRange (it fights from this far away; max 28, the DoT reaches 30)
        int vowMenderManaMax = 100;               // MenderManaMax
        int vowMenderManaPerSec = 3;              // MenderManaPerSec (in combat)
        int vowMenderManaPerSecOoc = 10;          // MenderManaPerSecOoc (out of combat)
        uint32_t vowMenderBoltSpell = 20695;      // MenderBoltSpell (Holy Smite, 1.5 s cast)
        int vowMenderBoltCost = 10;               // MenderBoltCost (mana)
        int vowMenderBoltPct = 100;               // MenderBoltPct (% of a normal creature's melee hit at the owner's level)
        uint32_t vowMenderDotSpell = 27605;       // MenderDotSpell (Shadow Word: Pain, 18 s, a tick every 3 s)
        int vowMenderDotCost = 15;                // MenderDotCost
        int vowMenderDotTickPct = 40;             // MenderDotTickPct (% of that melee hit per tick)
        int vowMenderDotTargets = 3;              // MenderDotTargets (enemies it keeps the DoT on)
        uint32_t vowMenderHealSpell = 29564;      // MenderHealSpell (Greater Heal, 2.5 s cast)
        int vowMenderHealCost = 35;               // MenderHealCost
        int vowMenderHealPct = 35;                // MenderHealPct (% of the target's maximum health)
        int vowMenderHealBelowPct = 60;           // MenderHealBelowPct (in combat: heals someone under this % health)
        int vowMenderHealOocBelowPct = 60;        // MenderHealOocBelowPct (out of combat; Renew tops up above it)
        uint32_t vowMenderHotSpell = 11640;       // MenderHotSpell (Renew, 15 s, a tick every 3 s)
        int vowMenderHotCost = 15;                // MenderHotCost
        int vowMenderHotTickPct = 4;              // MenderHotTickPct (% of the target's maximum health per tick)
        int vowMenderHotBelowPct = 85;            // MenderHotBelowPct (Renew on someone under this % without it)
        int vowMenderDamageReserve = 70;          // MenderDamageReserve (damage spells only while this much mana stays left)
        uint32_t vowMenderRespawnMs = 0;          // MenderRespawnMs (0 = only Summon Mender brings it back)
        int vowMenderSummonCostPct = 30;          // MenderSummonCostPct
        int32_t vowBloodMagicPct = 50;      // Arpg.Vow.BloodMagicPct (share of a mana cost paid with health)
        int32_t vowBloodMagicHealth = 2;    // Arpg.Vow.BloodMagicHealthPerMana
        uint32_t vowFesterChance = 15;      // Arpg.Vow.FesterChance (percent per tick)
        uint32_t vowPlagueTargets = 2;      // Arpg.Vow.PlagueTargets
        float vowPlagueRadius = 10.0f;      // Arpg.Vow.PlagueRadius
        int32_t vowPlagueDirectPct = -15;   // Arpg.Vow.PlagueDirectPct (direct hits)
        bool vowBots = true;                // Arpg.Vow.Bots (bots swear Vows from the role pools below)
        std::string vowBotTank = "3";       // Arpg.Vow.BotTank (Vow ids; tanks)
        std::string vowBotHealer = "18,19"; // Arpg.Vow.BotHealer
        std::string vowBotMelee = "2,4,11"; // Arpg.Vow.BotMelee
        std::string vowBotRanged = "2,5,11";// Arpg.Vow.BotRanged (hunters)
        std::string vowBotCaster = "2,10,16";// Arpg.Vow.BotCaster
        int materialMultMin = 2;            // Arpg.Loot.MaterialMultMin (trade goods in loot x min..max, rolled per stack)
        int materialMultMax = 4;            // Arpg.Loot.MaterialMultMax
        bool dkLevelOne = true;             // Arpg.DeathKnight.LevelOne (m15: DK spell levels, plate at 40, quest skip, outfit)
        bool shamanWeaponScaling = true;    // Arpg.Shaman.WeaponScaling (m49: Mental Quickness % follows the weapon)
        uint32_t shamanWeaponStrengthPct = 100; // Arpg.Shaman.WeaponStrengthPct (share of the weapon's difference carried over)
        uint32_t shamanWeaponFloorPct = 100; // Arpg.Shaman.WeaponFloorPct (a weaker weapon counts as this % of a normal one)
        uint32_t shamanWeaponCapPct = 200;  // Arpg.Shaman.WeaponCapPct (highest, % of the stock 65)
        bool shamanShieldEnabled = true;    // Arpg.Shaman.ShieldEnabled (m50: Enhancement with a shield; the parts below except ShieldLavaLash)
        bool shamanShieldLavaLash = true;   // Arpg.Shaman.ShieldLavaLash (no off-hand weapon: spread and bonuses on the main hand)
        bool shamanShieldFlametongue = true; // Arpg.Shaman.ShieldFlametongue (the shield counts as carrying Flametongue)
        uint32_t shamanShieldBlockBurnPct = 100; // Arpg.Shaman.ShieldBlockBurnPct (a block burns the attacker, % of a Flametongue hit)
        uint32_t shamanShieldMaelstromPct = 180; // Arpg.Shaman.ShieldMaelstromPct (Maelstrom Weapon proc rate, 100 = stock)
        bool rogueShieldEnabled = true;     // Arpg.Rogue.ShieldEnabled (m78: the main weapon stands in for the off hand behind a shield)
        bool rogueShieldSkills = true;      // Arpg.Rogue.ShieldSkills (off-hand halves of Mutilate, Killing Spree, Shuriken Toss)
        bool rogueShieldShiv = true;        // Arpg.Rogue.ShieldShiv (the client patch reads it too)
        bool rogueShieldStrike = true;      // Arpg.Rogue.ShieldStrike (a landed main-hand auto attack adds an off-hand hit)
        uint32_t rogueShieldStrikePct = 50; // Arpg.Rogue.ShieldStrikePct (its damage, % of a normal off-hand hit)
        uint32_t rogueShieldStrikeChance = 50; // Arpg.Rogue.ShieldStrikeChance (% of the landed auto attacks)
        uint32_t rogueShieldClassMask = 8;  // Arpg.Rogue.ShieldClassMask (classes it serves: 8 = rogue)
        uint32_t maleficCasterWeightPct = 300; // Arpg.Loot.MaleficCasterWeightPct (m69: Malefic's roll weight for Intellect builds, % of normal)
        bool dkWeaponScaling = true;        // Arpg.DeathKnight.WeaponScaling (m32: weapon-blind DK damage x weapon factor)
        uint32_t dkWeaponFloorPct = 50;     // Arpg.DeathKnight.WeaponFloorPct (m32: safety floor of the factor, %)
        uint32_t dkWeaponCapPct = 200;      // Arpg.DeathKnight.WeaponCapPct (m32: safety cap of the factor, %)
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
        float suWaterDistance = 10.0f;      // Arpg.Superunique.WaterDistance (m61: yards to the nearest water; 0 = anywhere)
        bool nodesLevelUp = true;           // Arpg.Nodes.LevelUp (m63: herb / ore nodes of the players' level in upscaled zones)
        int nodesKeepPct = 20;              // Arpg.Nodes.KeepPct (share of spots that stay as they are)
        bool materialsLevelUp = true;       // Arpg.Nodes.Materials (m63: leather and cloth by the monster's scaled level)
        uint32_t suSquareLeaveS = 120;      // Arpg.Superunique.SquareLeave (despawn after this long with nobody near)

        // Unique alert (change m10-unique-alert): ArpgUI banner when a Superunique / goblin is near
        float uniqueAlertRange = 100.0f;    // Arpg.Superunique.AlertRange (yards; 0 = off)
        float uniqueLeaveRange = 350.0f;    // Arpg.Superunique.AlertLeaveRange (farther: removed from the ArpgUI queue)

        // Jackpot drops (change m77-jackpot): one more item from any monster
        float jackpotChancePct = 1.0f;      // Arpg.Jackpot.ChancePct (% of kills; 0 = off)
        float jackpotBlue = 80.0f;          // Arpg.Jackpot.Blue / Purple / Unique (shares of the jackpots)
        float jackpotPurple = 17.0f;
        float jackpotUnique = 3.0f;

        // Quest loot (change m10-quest-loot)
        int questKeepRealPct = 85;          // Arpg.Quest.KeepRealPct (m73: a blue / epic reward this close to the blank's item level stays)
        bool questBlankRewards = true;      // Arpg.Quest.BlankRewards (a gear reward becomes its blank at your level)
        bool questChainRewards = true;      // Arpg.Quest.ChainRewards (m14: a 3+ chain end gives a scaled blue/epic blank)
        int questEssence = 10;              // Arpg.Quest.Essence (m70: Salvaged Essence per quest handed in)
        bool questEssenceRepeatDaily = true;// Arpg.Quest.EssenceRepeatDaily (m70: unlimited repeatables pay once a day each)
        bool questEssenceBackPay = true;    // Arpg.Quest.EssenceBackPay (m70: once per character, for quests done before)
        int questFullAffixLevel = 60;       // Arpg.Quest.FullAffixLevel (m18: quest / chain blanks roll the most affixes from here)
        int questChainBlueLevel = 20;       // Arpg.Quest.ChainBlueLevel (m18: a blue chain reward is green below this level)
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
        int wbExoticMaterials = 40;         // Arpg.Workbench.ExoticMaterials (m24: bracket materials per exotic gem / enchant)
        int wbExoticCopperMult = 5;         // Arpg.Workbench.ExoticCopperMult (m24: x bracket x CopperPerLevel)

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
        uint32_t mechFirstMinMs = 3000;     // Arpg.Mechanic.FirstMinMs / FirstMaxMs: first cast after the fight starts
        uint32_t mechFirstMaxMs = 5000;
        uint32_t mechEveryMinMs = 3000;    // Arpg.Mechanic.EveryMinMs / EveryMaxMs: between two casts of one Superunique
        uint32_t mechEveryMaxMs = 5000;
        int mechHitPct = 90;                // Arpg.Mechanic.HitPct (% of current health)
        int mechCompanionPct = 50;          // Arpg.Mechanic.CompanionPct (% of the hit the loot companion takes)
        int mechHitZonePct = 95;            // Arpg.Mechanic.HitZonePct (damage circle radius vs the drawn one)
        uint32_t mechArtSpell = 61882;      // Arpg.Mechanic.ArtSpell (Earthquake ground art)
        bool mechShapes = true;             // Arpg.Mechanic.Shapes (m43: our own ground shapes under the circles; the hit = the shape)
        uint32_t mechShapeVisualBase = 60000;   // Arpg.Mechanic.ShapeVisualBase (client ids, arpg/client-patch/ground_shapes.py)
        uint32_t mechShapeSpellBase = 910300;   // Arpg.Mechanic.ShapeSpellBase
        float mechShapeArtScale = 1.0f;     // Arpg.Mechanic.ShapeArtScale (drawn size correction)
        int mechShapeCirclePct = 75;        // Arpg.Mechanic.ShapeCirclePct (Earthquake circles on top of a shape; 0 = none)
        float mechHitHeight = 2.5f;         // Arpg.Mechanic.HitHeight (yd above the painted ground that still hit; 0 = any)
        bool mechLayers = true;             // Arpg.Mechanic.Layers (m58: a shape is drawn in several slices to follow the ground)
        float mechLayerSpacing = 3.3f;      // Arpg.Mechanic.LayerSpacing (yd between two slices = how high the client paints one)
        int mechLayersUp = 2;               // Arpg.Mechanic.LayersUp / LayersDown (most slices above / below the shape's middle)
        int mechLayersDown = 2;
        bool mechContour = false;           // Arpg.Mechanic.Contour (m45: line where a shape ends because of the height)
        int mechContourPct = 100;           // Arpg.Mechanic.ContourPct (strength, steps of 10; 0 = none)
        float mechContourThickness = 0.2f;  // Arpg.Mechanic.ContourThickness (yd)
        int mechContourMax = 40;            // Arpg.Mechanic.ContourMaxPieces (per shape; fewer = rougher line)
        float mechContourStep = 1.0f;       // Arpg.Mechanic.ContourStep (yd between ground samples)
        bool lobContour = false;            // Arpg.Lob.Contour
        float mechShapeLift = 0.0f;         // Arpg.Mechanic.ShapeLift (yd the shapes are placed above the ground)
        int mechShapeOutlinePct = 75;       // Arpg.Mechanic.ShapeOutlinePct (m44: strength of the outline, steps of 5; 0 = none)
        bool mechShapeFill = true;          // Arpg.Mechanic.ShapeFill (grows during the cast; false = full from the start)
        int mechShapeFillPct = 25;          // Arpg.Mechanic.ShapeFillPct (strength of the fill; 0 = none)
        uint32_t mechShapeFillLeadMs = 0;   // Arpg.Mechanic.ShapeFillLeadMs (full this long before the cast ends)
        int lobShapeOutlinePct = 75;        // Arpg.Lob.ShapeOutlinePct
        int lobShapeFillPct = 25;           // Arpg.Lob.ShapeFillPct (while the Lob flies)
        int lobPoolFillPct = 25;            // Arpg.Lob.PoolFillPct (the pool itself)
        uint32_t mechBoomSmall = 60081;     // Arpg.Mechanic.BoomSmall (explosion on circles below BoomSmallBelow yd)
        uint32_t mechBoomBig = 46419;       // Arpg.Mechanic.BoomBig
        float mechBoomSmallBelow = 4.0f;    // Arpg.Mechanic.BoomSmallBelow (radius, yd)
        uint32_t mechCarrierInterrupt = 24995;  // Arpg.Mechanic.CarrierInterruptible ("Pyroblast", dummy, interruptible)
        uint32_t mechCarrierSolid = 25150;  // Arpg.Mechanic.CarrierSolid ("Molten Rain", dummy, not interruptible)
        uint32_t mechStunCapMs = 2000;      // Arpg.Mechanic.StunCapMs
        int mechStunLevel = 60;             // Arpg.Mechanic.StunLevel (player level for the 5th, stun skill)
        bool mechSmallOn = true;            // Arpg.Mechanic.Small (m18: two small, fast, interruptible skills between the big ones)
        uint32_t mechSmallCastMs = 2500;    // Arpg.Mechanic.SmallCastMs
        uint32_t mechSmallSizePct = 60;     // Arpg.Mechanic.SmallSizePct (owner 2026-12-12: small skills' shapes at 60% of the big size)
        int mechSixCones = 1;               // Arpg.Mechanic.SixCones (m53: 0 one cone, 1 the small cone is six, 2 the big one too)
        bool mechStarburst = true;          // Arpg.Mechanic.Starburst (m72: the big cone is a starburst, Superuniques only)
        float mechStarburstPast = 20.0f;    // Arpg.Mechanic.StarburstPast (yd its cones reach beyond the target)
        uint32_t mechStarburstWaveMs = 2500;// Arpg.Mechanic.StarburstWaveMs (cast of the second wave into the gaps; 0 = none)
        bool mechCrossfire = true;          // Arpg.Mechanic.Crossfire (m72: the lane is beams, beams across, grid; Superuniques only)
        uint32_t mechCrossfireWaveMs = 2500;// Arpg.Mechanic.CrossfireWaveMs (cast of its second and third wave; 0 = only the first)
        bool mechDoubleCross = true;        // Arpg.Mechanic.DoubleCross (m53)
        bool mechFourTriangles = true;      // Arpg.Mechanic.FourTriangles (m55)
        // m54-superunique-movement
        bool moveOn = true;                 // Arpg.Move.Enabled
        uint32_t moveEvery = 3;             // Arpg.Move.Every
        int moveMinLevel = 15;              // Arpg.Move.MinLevel
        float movePullSpeed = 3.5f;         // Arpg.Move.PullSpeed (yd/s)
        float moveWindSpeed = 2.5f;         // Arpg.Move.WindSpeed (yd/s)
        int moveMaxSpeedPct = 50;           // Arpg.Move.MaxSpeedPct (% of the player's current run speed)
        float movePullSize = 20.0f;         // Arpg.Move.PullSize (yd, width of Undertow's circle)
        float movePushYards = 12.0f;        // Arpg.Move.PushYards
        float moveBlinkMin = 8.0f;          // Arpg.Move.BlinkMin
        float moveBlinkMax = 15.0f;         // Arpg.Move.BlinkMax
        uint32_t moveHookMs = 2000;         // Arpg.Move.HookMs (m56)
        float moveHeadwindSpeed = 3.5f;     // Arpg.Move.HeadwindSpeed (yd/s, m56)
        float moveSpinSpeed = 2.5f;         // Arpg.Move.SpinSpeed (yd/s, m56)
        uint32_t moveReactMs = 2500;        // Arpg.Move.ReactMs
        int mechSmallHitPct = 50;           // Arpg.Mechanic.SmallHitPct (% of MAXIMUM health)
        bool mechReductionOn = true;        // Arpg.Mechanic.Reduction (m19b: "damage taken %" cooldowns / passives reduce the hits)
        std::string suCcTiers = "70,90,99"; // Arpg.Superunique.CcReduction (m18: % shorter crowd control, 1st / 2nd / 3rd+ in a row)
        uint32_t suCcWindowMs = 10000;      // Arpg.Superunique.CcWindowMs (no crowd control this long -> back to the first step)
        uint32_t suCcPlayerWindowMs = 30000; // Arpg.Superunique.CcOnPlayerWindowMs (m31: window after a Superunique's first CC on a player; 0 = off)
        int suCcPlayerPct = 50;             // Arpg.Superunique.CcOnPlayerPct (m31: % shorter, every later CC in that window)
        bool suTestNoSpawn = false;         // Arpg.Superunique.TestNoSpawn (owner 2026-12-06: the test characters Arpgtest* pull in
                                            // no Superuniques - fight tests at the quiet spot got attacked by a square's spawn)
        // m19-superunique-lob: a thrown missile (fixed flight) leaving a coloured pool; lists are in colour order
        // venom, embers, frost, shadow, radiance, storm (Core/Lob.h).
        int hearthCooldownSec = 120;         // Arpg.Hearthstone.CooldownSec (m21; 0 = the stock 30 min)
        std::string startNeutralFactions = "941 978";   // Arpg.Reputation.StartNeutral (m68: Unfriendly -> Neutral at login)
        bool taxiCatchUp = true;             // Arpg.Taxi.CatchUp (m22: a new flight path brings the lower zones' paths)
        bool altCatchUp = true;              // Arpg.AltCatchUp.Enable (m27: companion raises an alt to the account's level)
        int altCatchUpStep = 5;              // Arpg.AltCatchUp.Step (level options in steps of this)
        bool altCatchUpTaxi = true;          // Arpg.AltCatchUp.CopyTaxi (m27: copy flight paths from an account mate)
        int craftCastMs = 50;                // Arpg.Craft.CastMs (m28: profession crafts cast this fast; -1 = normal)
        int scriptUldamanIronayaSealMs = 4000;   // Arpg.Script.UldamanIronayaSealMs (Keystone -> Ironaya awake; stock 27000, -1 = stock)
        // q5-sunsong-farm: the Sunsong Ranch farm (World/Farm, Core/Farm)
        bool farmEnabled = true;             // Arpg.Farm.Enable
        uint32_t farmArea = 6039;            // Arpg.Farm.Area (Sunsong Ranch)
        uint32_t farmGrowMinutes = 10;       // Arpg.Farm.GrowMinutes (owner 2026-12-09: 10)
        uint32_t farmProblemPct = 30;        // Arpg.Farm.ProblemChancePct (grown crop has a problem to fix)
        uint32_t farmBurstingPct = 5;        // Arpg.Farm.BurstingChancePct
        uint32_t farmPlumpPct = 15;          // Arpg.Farm.PlumpChancePct
        uint32_t farmRuntyPct = 10;          // Arpg.Farm.RuntyChancePct
        uint32_t farmStartPlots = 0;         // Arpg.Farm.StartPlots (on top of arpg_farm_unlock)
        uint32_t farmUpdateSeconds = 2;      // Arpg.Farm.UpdateSeconds (arrival check + growth tick)
        uint32_t farmUntilledEntry = 58562;  // Arpg.Farm.UntilledEntry
        uint32_t farmTilledEntry = 58563;    // Arpg.Farm.TilledEntry
        uint32_t farmOccupiedEntry = 60172;  // Arpg.Farm.OccupiedEntry
        uint32_t farmTillSpell = 111003;     // Arpg.Farm.TillSpell (click on Untilled Soil)
        uint32_t farmWaterSpell = 111108;    // Arpg.Farm.WaterSpell (Rusty Watering Can: Parched)
        uint32_t farmSpraySpell = 115481;    // Arpg.Farm.SpraySpell (Vintage Bug Sprayer: Infested)
        uint32_t farmGrabSpell = 115503;     // Arpg.Farm.GrabSpell (click: Wiggling / Occupied pest, Smothered / Tangled / Wild pull)
        uint32_t farmGuardSpell = 115591;    // Arpg.Farm.GuardSpell (click: Alluring hawk)
        uint32_t farmVirmenEntry = 60039;    // Arpg.Farm.VirmenEntry (Voracious Virmen, Wiggling)
        uint32_t farmHawkEntry = 60072;      // Arpg.Farm.HawkEntry (Swooping Plainshawk, Alluring)
        uint32_t farmSquatterEntry = 60174;  // Arpg.Farm.SquatterEntry (Squatting Virmen, Occupied Soil)
        uint32_t farmTillCredit = 59985;     // Arpg.Farm.TillCredit (Learn and Grow II "Soil Tilled"; 0 = none)
        float farmBagRange = 8.0f;           // Arpg.Farm.BagRange (yd: a seed bag plants every tilled plot this close)
        int warlockTankCritPct = 6;         // Arpg.Warlock.TankCritReductionPct (m20: Dark Apotheosis, less chance to be crit)
        // m20b-warlock-tank (owner 2026-12-05): Dark Apotheosis as a real tank.
        int warlockVengeanceSpPct = 50;     // Arpg.Warlock.VengeanceSpPct (spell-power Vengeance, % of the plate tanks' amount)
        int warlockStaminaPct = 25;         // Arpg.Warlock.TankStaminaPct
        int warlockArmorPct = 0;            // Arpg.Warlock.TankArmorPct (extra armor from items; set after the cloth measurement)
        float warlockFuryPerPct = 3.0f;     // Arpg.Warlock.FuryPerPctTaken (Demonic Fury per 1% of maximum health lost)
        int warlockSlashHealPct = 15;       // Arpg.Warlock.SlashHealPct (Demonic Slash heals this % of its damage)
        int warlockResolveCdSec = 120;      // Arpg.Warlock.TankResolveCooldownSec (Unending Resolve in Dark Apotheosis; 0 = stock)
        int warlockGuardFury = 40;          // Arpg.Warlock.GuardFuryCost (Demonic Bulwark 910172)
        uint32_t warlockGuardMs = 6000;     // Arpg.Warlock.GuardMs
        int warlockGuardPct = 25;           // Arpg.Warlock.GuardPct (% less physical damage taken)
        float warlockAoeTauntRange = 10.0f; // Arpg.Warlock.TankAoeTauntRange (Hellfire in Dark Apotheosis taunts within this)
        uint32_t warlockAoeTauntCdMs = 8000; // Arpg.Warlock.TankAoeTauntCdMs (0 = AoE taunt off)
        // Demonic Siphon 910173 (Drain Life in Dark Apotheosis): Arpg.Warlock.Siphon*
        int siphonFury = 60;                // FuryCost (owner 2026-12-06: was 30)
        float siphonRange = 8.0f;           // Range (yd around the warlock)
        int siphonSpPct = 60;               // SpellPowerPct (damage = BasePerLevel x level + this % of spell power, per enemy)
        int siphonBasePerLevel = 8;         // BasePerLevel
        int siphonHealPct = 30;             // HealPct (of all damage dealt)
        int siphonDrainGlyphPct = 50;       // DrainGlyphPct: % of Glyph of Drain Life's heal bonus that Siphon gets (owner 2026-12-17)
        uint32_t siphonCdMs = 1500;         // CooldownMs
        uint32_t siphonEmote = 463;         // Emote (owner 2026-12-10: cast animation on the warlock; 463 SpellCastOmni, 0 = none)
        uint32_t siphonArt = 109198;        // Art (ground circle around the warlock; 0 = none)
        float siphonArtRadius = 10.0f;      // ArtRadius (yd the art covers at scale 1)
        uint32_t siphonArtMs = 1000;        // ArtMs
        uint32_t siphonRay = 910182;        // Ray (missile thrown from each enemy hit to the warlock; 0 = none)
        // m20c-warlock-tank-dps (owner 2026-12-15): single-target damage for the Dark Apotheosis tank.
        uint32_t warlockSlashRechargeMs = 3000; // Arpg.Warlock.SlashRechargeMs (Demonic Slash charge refill; 0 = stock 4500)
        int warlockMoltenCoreCastPct = 100;     // Arpg.Warlock.MoltenCoreCastPct (Soul Fire cast time cut; 100 = instant, 0 = stock 50)
        bool warlockMoltenCoreNormalCrit = false; // Arpg.Warlock.MoltenCoreNormalCrit (1 = an instant Molten Core Soul Fire rolls crit normally)
        bool warlockImpsHideFlying = true;     // Arpg.Warlock.ImpsHideFlying (m47: Wild Imps away while flying, back on landing)
        bool lootPetHideFlying = true;         // Arpg.LootPet.HideFlying (m47: the loot companion too)
        bool warlockImpThreatToOwner = true;   // Arpg.Warlock.ImpThreatToOwner (Wild Imps' threat counts as the warlock's in Dark Apotheosis)
        bool lobOn = true;                  // Arpg.Lob.Enabled
        uint32_t lobEveryMinMs = 5000;      // Arpg.Lob.EveryMinMs / EveryMaxMs: own timer, the first one too
        uint32_t lobEveryMaxMs = 10000;
        uint32_t lobFlightMs = 2500;        // Arpg.Lob.FlightMs (server side; the missile spells' Speed must say the same)
        uint32_t lobPoolMs = 10000;         // Arpg.Lob.PoolMs (pool life)
        float lobPoolRadius = 6.0f;         // Arpg.Lob.PoolRadius (yd; owner 2026-12-12: 8 -> 6, slightly smaller pools)
        int lobTickPct = 10;                // Arpg.Lob.TickPct (% of maximum health per second inside)
        int lobPetPct = 50;                 // Arpg.Lob.PetPct (% of that for pets and guardians)
        uint32_t lobScanMs = 500;           // Arpg.Lob.ScanMs (enter / leave check)
        std::string lobMissiles = "910200,910201,910202,910203,910204,910205";   // Arpg.Lob.Missile (missile spells)
        std::string lobDebuffs = "910210,910211,910212,910213,910214,910215";    // Arpg.Lob.Debuff (pool debuffs)
        std::string lobArt = "37615,30129,72217,109198,88685,6535";               // Arpg.Lob.Art (pool art spells)
        std::string lobArtRadius = "10,10,10,10,10,10";                         // Arpg.Lob.ArtRadius (yd of each art at scale 1)
        // Owner 2026-12-05: the missile was hard to see in melee range (2.5 s over 3 yd barely moves or arcs). An "X marks the
        // spot" marker lies where it lands until the pool appears, and the missile is launched from above the Superunique.
        uint32_t lobMarkerArt = 84999;      // Arpg.Lob.MarkerArt (ground art spell; 0 = no marker)
        float lobMarkerArtRadius = 3.0f;    // Arpg.Lob.MarkerArtRadius (yd the art covers at scale 1)
        float lobMarkerRadius = 3.0f;       // Arpg.Lob.MarkerRadius (yd it is drawn at)
        float lobLaunchHeight = 8.0f;       // Arpg.Lob.LaunchHeight (yd above the Superunique; 0 = thrown by the Superunique itself)
        uint32_t lobLaunchPrepareMs = 1000; // Arpg.Lob.LaunchPrepareMs (the thrower appears this long before the throw: client sees it)
        // m42-boss-skills (owner 2026-12-23): 5-man bosses, smaller hits than a Superunique's.
        bool bossSkillOn = true;            // Arpg.BossSkill.Enabled
        int bossSkillMaxLevel = 60;         // Arpg.BossSkill.MaxLevel (original level of the boss)
        uint32_t bossSkillFirstMinMs = 5000;   // Arpg.BossSkill.FirstMinMs / FirstMaxMs (into the fight)
        uint32_t bossSkillFirstMaxMs = 8000;
        uint32_t bossSkillEveryMinMs = 8000;   // Arpg.BossSkill.EveryMinMs / EveryMaxMs (after the last one ended)
        uint32_t bossSkillEveryMaxMs = 12000;
        int bossSkillQuickPct = 30;         // Arpg.BossSkill.QuickPct (% of MAXIMUM health)
        int bossSkillSlowPct = 60;          // Arpg.BossSkill.SlowPct (% of current health)
        int bossSkillLobPct = 5;            // Arpg.BossSkill.LobPct (% of maximum health per second)
        bool bossSkillWithBots = false;     // Arpg.BossSkill.WithBots
        float bossMinDamage = 6.0f;         // Arpg.Dungeon.BossMinDamage (0 = off)
        int bossMinDamageMaxLevel = 60;     // Arpg.Dungeon.BossMinDamageMaxLevel
        bool dungeonSpellLevelOnce = true;  // Arpg.Dungeon.SpellLevelOnce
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

            gauntletEnabled = f.GetBool("Arpg.Gauntlet.Enabled", true);
            gauntletMinLevel = std::clamp(f.GetInt("Arpg.Gauntlet.MinLevel", 10), 1, 100);
            gauntletLevelRange = std::clamp(f.GetInt("Arpg.Gauntlet.LevelRange", 2), 0, 100);
            gauntletPauseS = uint32_t(std::clamp(f.GetInt("Arpg.Gauntlet.PauseSeconds", 10), 0, 600));
            gauntletReviveS = uint32_t(std::clamp(f.GetInt("Arpg.Gauntlet.ReviveSeconds", 8), 0, 600));
            gauntletResumeMin = uint32_t(std::clamp(f.GetInt("Arpg.Gauntlet.ResumeMinutes", 60), 1, 10000));
            gauntletXpCapPct = std::clamp(f.GetFloat("Arpg.Gauntlet.XpCapPct", 50.0f), 0.0f, 100000.0f);
            gauntletXpMinPct = std::clamp(f.GetFloat("Arpg.Gauntlet.XpMinPct", 10.0f), 0.0f, 100.0f);
            gauntletNodes = std::clamp(f.GetInt("Arpg.Gauntlet.Nodes", 15), 0, 100);
            gauntletFinishPurple = f.GetBool("Arpg.Gauntlet.FinishPurple", true);
            gauntletFinishUniqueRolls = std::clamp(f.GetInt("Arpg.Gauntlet.FinishUniqueRolls", 1), 0, 10);
            gauntletPartyHealth = f.GetBool("Arpg.Gauntlet.PartyHealth", true);
            gauntletMaxHeight = std::clamp(f.GetFloat("Arpg.Gauntlet.MaxHeight", 6.0f), 0.0f, 100.0f);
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
            disenchantAnySkill = f.GetBool("Arpg.Disenchant.AnySkill", true);
            itemLockEnabled = f.GetBool("Arpg.ItemLock.Enabled", true);
            disenchantAlwaysSkillUp = f.GetBool("Arpg.Disenchant.AlwaysSkillUp", true);
            gatherNoFail = f.GetBool("Arpg.Gather.NoFail", true);
            questTalkOnHello = f.GetBool("Arpg.Quest.TalkOnHello", true);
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
            vowRollDurationPct = uint32_t(std::clamp(f.GetInt("Arpg.Vow.RollDurationPct", 50), 10, 100));
            vowRollSpeedPct = std::clamp(f.GetInt("Arpg.Vow.RollSpeedPct", 40), 0, 200);
            vowRollSpeedS = uint32_t(std::clamp(f.GetInt("Arpg.Vow.RollSpeedSeconds", 3), 1, 30));
            vowWardenCcPct = uint32_t(std::clamp(f.GetInt("Arpg.Vow.WardenCcPct", 50), 0, 300));
            vowShackleS = uint32_t(std::clamp(f.GetInt("Arpg.Vow.ShackleSeconds", 3), 1, 10));
            vowReaverSplashPct = std::clamp(f.GetInt("Arpg.Vow.ReaverSplashPct", 35), 0, 200);
            vowReaverMainPct = std::clamp(f.GetInt("Arpg.Vow.ReaverMainPct", 85), 0, 200);
            vowReaverRadius = std::clamp(f.GetFloat("Arpg.Vow.ReaverRadius", 5.0f), 1.0f, 20.0f);
            vowGunslingerRange = std::clamp(f.GetFloat("Arpg.Vow.GunslingerRange", 8.0f), 0.0f, 100.0f);
            vowReaverMaxTargets = uint32_t(std::clamp(f.GetInt("Arpg.Vow.ReaverMaxTargets", 5), 1, 20));
            vowChainPct = std::clamp(f.GetInt("Arpg.Vow.ChainPct", 40), 0, 200);
            vowChainRadius = std::clamp(f.GetFloat("Arpg.Vow.ChainRadius", 10.0f), 1.0f, 40.0f);
            vowExecuteBelowPct = std::clamp(f.GetInt("Arpg.Vow.ExecuteBelowPct", 30), 1, 99);
            vowExecuteBonusPct = std::clamp(f.GetInt("Arpg.Vow.ExecuteBonusPct", 30), 0, 500);
            vowExecuteAbovePct = std::clamp(f.GetInt("Arpg.Vow.ExecuteAbovePct", -15), -90, 100);
            vowPyrePct = std::clamp(f.GetInt("Arpg.Vow.PyrePct", 35), 0, 300);
            vowPyreRadius = std::clamp(f.GetFloat("Arpg.Vow.PyreRadius", 8.0f), 1.0f, 30.0f);
            vowMomentumStepPct = std::clamp(f.GetInt("Arpg.Vow.MomentumStepPct", 5), 0, 50);
            vowMomentumMaxStacks = std::clamp(f.GetInt("Arpg.Vow.MomentumMaxStacks", 5), 1, 20);
            vowMomentumStillMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.MomentumStillMs", 2000), 200, 30000));
            vowMomentumStillPct = std::clamp(f.GetInt("Arpg.Vow.MomentumStillPct", -10), -90, 0);
            vowPackleaderPct = std::clamp(f.GetInt("Arpg.Vow.PackleaderPct", 50), 0, 500);
            vowEchoChance = uint32_t(std::clamp(f.GetInt("Arpg.Vow.EchoChance", 15), 0, 100));
            vowEchoPct = std::clamp(f.GetInt("Arpg.Vow.EchoPct", 50), 0, 200);
            vowPhalanxPct = std::clamp(f.GetInt("Arpg.Vow.PhalanxPct", 50), 0, 300);
            vowMartyrOtherPct = std::clamp(f.GetInt("Arpg.Vow.MartyrOtherPct", 30), 0, 300);
            vowMartyrSelfPct = std::clamp(f.GetInt("Arpg.Vow.MartyrSelfPct", -50), -100, 0);
            vowSanctuaryPct = std::clamp(f.GetInt("Arpg.Vow.SanctuaryPct", 25), 0, 200);
            vowSanctuaryRadius = std::clamp(f.GetFloat("Arpg.Vow.SanctuaryRadius", 8.0f), 1.0f, 40.0f);
            vowOverflowMaxPct = std::clamp(f.GetInt("Arpg.Vow.OverflowMaxPct", 30), 0, 200);
            vowGuardianCooldownS = uint32_t(std::clamp(f.GetInt("Arpg.Vow.GuardianCooldown", 120), 1, 3600));
            vowGuardianSavePct = std::clamp(f.GetInt("Arpg.Vow.GuardianSavePct", 20), 1, 100);
            vowFieldMedicCooldownS = uint32_t(std::clamp(f.GetInt("Arpg.Vow.FieldMedicCooldown", 10), 0, 600));
            vowWitherDotPct = std::clamp(f.GetInt("Arpg.Vow.WitherDotPct", 40), 0, 300);
            vowWitherDirectPct = std::clamp(f.GetInt("Arpg.Vow.WitherDirectPct", -30), -90, 0);
            vowLingerPct = std::clamp(f.GetInt("Arpg.Vow.LingerPct", 50), 0, 300);
            vowSalvoPct = std::clamp(f.GetInt("Arpg.Vow.SalvoPct", 40), 0, 300);
            vowSalvoMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.SalvoMs", 5000), 500, 60000));
            vowSalvoAfterPct = std::clamp(f.GetInt("Arpg.Vow.SalvoAfterPct", -10), -90, 0);
            vowOverdrivePct = std::clamp(f.GetInt("Arpg.Vow.OverdrivePct", 30), 0, 300);
            vowRavenousHealPct = std::clamp(f.GetInt("Arpg.Vow.RavenousHealPct", 8), 0, 100);
            vowRavenousPowerPct = std::clamp(f.GetInt("Arpg.Vow.RavenousPowerPct", 15), 0, 100);
            vowSoulbondPetPct = std::clamp(f.GetInt("Arpg.Vow.SoulbondPetPct", 60), 0, 100);
            vowSoulbondSharePct = std::clamp(f.GetInt("Arpg.Vow.SoulbondSharePct", 30), 0, 100);
            vowRestlessMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.RestlessMs", 3000), 0, 60000));
            vowRestlessMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.RestlessMinCooldownMs", 30000), 0, 600000));
            vowChainReactionPct = std::clamp(f.GetInt("Arpg.Vow.ChainReactionPct", 20), 0, 300);
            vowChainReactionRadius = std::clamp(f.GetFloat("Arpg.Vow.ChainReactionRadius", 10.0f), 1.0f, 40.0f);
            vowChainReactionElitePct = std::clamp(f.GetInt("Arpg.Vow.ChainReactionElitePct", -10), -90, 0);
            vowPurifierMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.PurifierMs", 8000), 1000, 600000));
            vowBodyguardEntry = uint32_t(std::max(0, f.GetInt("Arpg.Vow.BodyguardEntry", 1000011)));
            vowBodyguardHealthPct = std::clamp(f.GetInt("Arpg.Vow.BodyguardHealthPct", 100), 1, 1000);
            vowBodyguardDamagePct = std::clamp(f.GetInt("Arpg.Vow.BodyguardDamagePct", 100), 0, 1000);
            vowBodyguardArmorPct = std::clamp(f.GetInt("Arpg.Vow.BodyguardArmorPct", 200), 0, 2000);
            vowBodyguardTauntSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.BodyguardTauntSpell", 17735)));
            vowBodyguardTauntCdMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.BodyguardTauntCdMs", 8000), 500, 600000));
            vowBodyguardTauntRange = std::clamp(f.GetFloat("Arpg.Vow.BodyguardTauntRange", 30.0f), 5.0f, 60.0f);
            vowBodyguardStrikeSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.BodyguardStrikeSpell", 3716)));
            vowBodyguardStrikeCdMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.BodyguardStrikeCdMs", 3000), 500, 600000));
            vowBodyguardStrikeEnergy = std::clamp(f.GetInt("Arpg.Vow.BodyguardStrikeEnergy", 40), 0, 100);
            vowBodyguardStrikePct = std::clamp(f.GetInt("Arpg.Vow.BodyguardStrikePct", 200), 0, 5000);
            vowBodyguardEnergyPerSec = std::clamp(f.GetInt("Arpg.Vow.BodyguardEnergyPerSec", 10), 0, 100);
            vowBodyguardRespawnMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.BodyguardRespawnMs", 0), 0, 3600000));
            vowBodyguardSummonCostPct = std::clamp(f.GetInt("Arpg.Vow.BodyguardSummonCostPct", 30), 0, 100);
            vowMenderEntry = uint32_t(std::max(0, f.GetInt("Arpg.Vow.MenderEntry", 1000012)));
            vowMenderHealthPct = std::clamp(f.GetInt("Arpg.Vow.MenderHealthPct", 60), 1, 1000);
            vowMenderArmorPct = std::clamp(f.GetInt("Arpg.Vow.MenderArmorPct", 100), 0, 2000);
            vowMenderRange = std::clamp(f.GetFloat("Arpg.Vow.MenderRange", 28.0f), 5.0f, 28.0f);
            vowMenderManaMax = std::clamp(f.GetInt("Arpg.Vow.MenderManaMax", 100), 1, 100000);
            vowMenderManaPerSec = std::clamp(f.GetInt("Arpg.Vow.MenderManaPerSec", 3), 0, 100000);
            vowMenderManaPerSecOoc = std::clamp(f.GetInt("Arpg.Vow.MenderManaPerSecOoc", 10), 0, 100000);
            vowMenderBoltSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.MenderBoltSpell", 20695)));
            vowMenderBoltCost = std::clamp(f.GetInt("Arpg.Vow.MenderBoltCost", 10), 0, 100000);
            vowMenderBoltPct = std::clamp(f.GetInt("Arpg.Vow.MenderBoltPct", 100), 0, 5000);
            vowMenderDotSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.MenderDotSpell", 27605)));
            vowMenderDotCost = std::clamp(f.GetInt("Arpg.Vow.MenderDotCost", 15), 0, 100000);
            vowMenderDotTickPct = std::clamp(f.GetInt("Arpg.Vow.MenderDotTickPct", 40), 0, 5000);
            vowMenderDotTargets = std::clamp(f.GetInt("Arpg.Vow.MenderDotTargets", 3), 0, 10);
            vowMenderHealSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.MenderHealSpell", 29564)));
            vowMenderHealCost = std::clamp(f.GetInt("Arpg.Vow.MenderHealCost", 35), 0, 100000);
            vowMenderHealPct = std::clamp(f.GetInt("Arpg.Vow.MenderHealPct", 35), 0, 100);
            vowMenderHealBelowPct = std::clamp(f.GetInt("Arpg.Vow.MenderHealBelowPct", 60), 0, 100);
            vowMenderHealOocBelowPct = std::clamp(f.GetInt("Arpg.Vow.MenderHealOocBelowPct", 60), 0, 100);
            vowMenderHotSpell = uint32_t(std::max(0, f.GetInt("Arpg.Vow.MenderHotSpell", 11640)));
            vowMenderHotCost = std::clamp(f.GetInt("Arpg.Vow.MenderHotCost", 15), 0, 100000);
            vowMenderHotTickPct = std::clamp(f.GetInt("Arpg.Vow.MenderHotTickPct", 4), 0, 100);
            vowMenderHotBelowPct = std::clamp(f.GetInt("Arpg.Vow.MenderHotBelowPct", 85), 0, 100);
            vowMenderDamageReserve = std::clamp(f.GetInt("Arpg.Vow.MenderDamageReserve", 70), 0, 100000);
            vowMenderRespawnMs = uint32_t(std::clamp(f.GetInt("Arpg.Vow.MenderRespawnMs", 0), 0, 3600000));
            vowMenderSummonCostPct = std::clamp(f.GetInt("Arpg.Vow.MenderSummonCostPct", 30), 0, 100);
            vowBloodMagicPct = std::clamp(f.GetInt("Arpg.Vow.BloodMagicPct", 50), 0, 100);
            vowBloodMagicHealth = std::clamp(f.GetInt("Arpg.Vow.BloodMagicHealthPerMana", 2), 0, 20);
            vowContagionPct = std::clamp(f.GetInt("Arpg.Vow.ContagionPct", 20), 0, 200);
            vowContagionRadius = std::clamp(f.GetFloat("Arpg.Vow.ContagionRadius", 5.0f), 1.0f, 30.0f);
            vowContagionDurationPct = std::clamp(f.GetInt("Arpg.Vow.ContagionDurationPct", -20), -90, 0);
            vowFesterChance = uint32_t(std::clamp(f.GetInt("Arpg.Vow.FesterChance", 15), 0, 100));
            vowPlagueTargets = uint32_t(std::clamp(f.GetInt("Arpg.Vow.PlagueTargets", 2), 1, 10));
            vowPlagueRadius = std::clamp(f.GetFloat("Arpg.Vow.PlagueRadius", 10.0f), 1.0f, 40.0f);
            vowPlagueDirectPct = std::clamp(f.GetInt("Arpg.Vow.PlagueDirectPct", -15), -90, 0);
            vowBots = f.GetBool("Arpg.Vow.Bots", true);
            vowBotTank = f.GetString("Arpg.Vow.BotTank", "3");
            vowBotHealer = f.GetString("Arpg.Vow.BotHealer", "18,19");
            vowBotMelee = f.GetString("Arpg.Vow.BotMelee", "2,4,11");
            vowBotRanged = f.GetString("Arpg.Vow.BotRanged", "2,5,11");
            vowBotCaster = f.GetString("Arpg.Vow.BotCaster", "2,10,16");
            materialMultMin = std::clamp(f.GetInt("Arpg.Loot.MaterialMultMin", 2), 1, 20);
            materialMultMax = std::clamp(f.GetInt("Arpg.Loot.MaterialMultMax", 4), materialMultMin, 20);
            dkLevelOne = f.GetBool("Arpg.DeathKnight.LevelOne", true);
            shamanWeaponScaling = f.GetBool("Arpg.Shaman.WeaponScaling", true);
            shamanWeaponStrengthPct = uint32_t(std::clamp(f.GetInt("Arpg.Shaman.WeaponStrengthPct", 100), 0, 300));
            shamanWeaponFloorPct = uint32_t(std::clamp(f.GetInt("Arpg.Shaman.WeaponFloorPct", 100), 0, 100));
            shamanWeaponCapPct = uint32_t(std::clamp(f.GetInt("Arpg.Shaman.WeaponCapPct", 200), 100, 1000));
            shamanShieldEnabled = f.GetBool("Arpg.Shaman.ShieldEnabled", true);
            shamanShieldLavaLash = f.GetBool("Arpg.Shaman.ShieldLavaLash", true);
            shamanShieldFlametongue = f.GetBool("Arpg.Shaman.ShieldFlametongue", true);
            shamanShieldBlockBurnPct = uint32_t(std::clamp(f.GetInt("Arpg.Shaman.ShieldBlockBurnPct", 100), 0, 1000));
            shamanShieldMaelstromPct = uint32_t(std::clamp(f.GetInt("Arpg.Shaman.ShieldMaelstromPct", 180), 0, 1000));
            rogueShieldEnabled = f.GetBool("Arpg.Rogue.ShieldEnabled", true);
            rogueShieldSkills = f.GetBool("Arpg.Rogue.ShieldSkills", true);
            rogueShieldShiv = f.GetBool("Arpg.Rogue.ShieldShiv", true);
            rogueShieldStrike = f.GetBool("Arpg.Rogue.ShieldStrike", true);
            rogueShieldStrikePct = uint32_t(std::clamp(f.GetInt("Arpg.Rogue.ShieldStrikePct", 50), 1, 1000));
            rogueShieldStrikeChance = uint32_t(std::clamp(f.GetInt("Arpg.Rogue.ShieldStrikeChance", 50), 0, 100));
            rogueShieldClassMask = uint32_t(std::clamp(f.GetInt("Arpg.Rogue.ShieldClassMask", 8), 0, 0xFFFF));
            maleficCasterWeightPct = uint32_t(std::clamp(f.GetInt("Arpg.Loot.MaleficCasterWeightPct", 300), 0, 2000));
            dkWeaponScaling = f.GetBool("Arpg.DeathKnight.WeaponScaling", true);
            dkWeaponFloorPct = uint32_t(std::clamp(f.GetInt("Arpg.DeathKnight.WeaponFloorPct", 50), 0, 100));
            dkWeaponCapPct = uint32_t(std::clamp(f.GetInt("Arpg.DeathKnight.WeaponCapPct", 200), 100, 1000));
            nextTierMin = std::clamp(f.GetInt("Arpg.Gather.NextTierMin", 1), 1, 50);
            nextTierMax = std::clamp(f.GetInt("Arpg.Gather.NextTierMax", 4), 0, 50);
            craftYellowExtend = uint32_t(std::clamp(f.GetInt("Arpg.Craft.YellowExtend", 25), 0, 600));
            craftGreyExtend = uint32_t(std::clamp(f.GetInt("Arpg.Craft.GreyExtend", 50), 0, 600));
            specDropPct = std::clamp(f.GetInt("Arpg.Loot.SpecDropPct", 65), 0, 100);
            classDropPct = std::clamp(f.GetInt("Arpg.Loot.ClassDropPct", 25), 0, 100 - specDropPct);
            procGlobalCooldownMs = uint32_t(std::clamp(f.GetInt("Arpg.Proc.GlobalCooldownMs", 1000), 0, 60000));
            procDamageVariancePct = std::clamp(f.GetInt("Arpg.Proc.DamageVariancePct", 10), 0, 90);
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
            suWaterDistance = std::clamp(f.GetFloat("Arpg.Superunique.WaterDistance", 10.0f), 0.0f, 40.0f);
            nodesLevelUp = f.GetBool("Arpg.Nodes.LevelUp", true);
            nodesKeepPct = std::clamp(f.GetInt("Arpg.Nodes.KeepPct", 20), 0, 100);
            materialsLevelUp = f.GetBool("Arpg.Nodes.Materials", true);
            suSquareLeaveS = uint32_t(std::max(10, f.GetInt("Arpg.Superunique.SquareLeave", 120)));
            jackpotChancePct = std::clamp(f.GetFloat("Arpg.Jackpot.ChancePct", 1.0f), 0.0f, 100.0f);
            jackpotBlue = std::max(0.0f, f.GetFloat("Arpg.Jackpot.Blue", 80.0f));
            jackpotPurple = std::max(0.0f, f.GetFloat("Arpg.Jackpot.Purple", 17.0f));
            jackpotUnique = std::max(0.0f, f.GetFloat("Arpg.Jackpot.Unique", 3.0f));
            questKeepRealPct = std::clamp(f.GetInt("Arpg.Quest.KeepRealPct", 85), 0, 1000);
            questBlankRewards = f.GetBool("Arpg.Quest.BlankRewards", true);
            questChainRewards = f.GetBool("Arpg.Quest.ChainRewards", true);
            questEssence = std::clamp(f.GetInt("Arpg.Quest.Essence", 10), 0, 999);
            questEssenceRepeatDaily = f.GetBool("Arpg.Quest.EssenceRepeatDaily", true);
            questEssenceBackPay = f.GetBool("Arpg.Quest.EssenceBackPay", true);
            questFullAffixLevel = std::clamp(f.GetInt("Arpg.Quest.FullAffixLevel", 60), 1, 100);
            questChainBlueLevel = std::clamp(f.GetInt("Arpg.Quest.ChainBlueLevel", 20), 1, 100);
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
            wbExoticMaterials = std::clamp(f.GetInt("Arpg.Workbench.ExoticMaterials", 40), 1, 1000);
            wbExoticCopperMult = std::clamp(f.GetInt("Arpg.Workbench.ExoticCopperMult", 5), 0, 1000);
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
            mechFirstMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.FirstMinMs", 3000), 0, 600000));
            mechFirstMaxMs = std::max(mechFirstMinMs, uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.FirstMaxMs", 5000), 0, 600000)));
            mechEveryMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.EveryMinMs", 3000), 2000, 600000));
            mechEveryMaxMs = std::max(mechEveryMinMs, uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.EveryMaxMs", 5000), 2000, 600000)));
            mechHitPct = std::clamp(f.GetInt("Arpg.Mechanic.HitPct", 90), 0, 100);
            mechCompanionPct = std::clamp(f.GetInt("Arpg.Mechanic.CompanionPct", 50), 0, 100);
            mechHitZonePct = std::clamp(f.GetInt("Arpg.Mechanic.HitZonePct", 95), 50, 100);
            mechArtSpell = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.ArtSpell", 61882)));
            mechShapes = f.GetInt("Arpg.Mechanic.Shapes", 1) != 0;
            mechShapeVisualBase = uint32_t(std::max(1, f.GetInt("Arpg.Mechanic.ShapeVisualBase", 60000)));
            mechShapeSpellBase = uint32_t(std::max(1, f.GetInt("Arpg.Mechanic.ShapeSpellBase", 910300)));
            mechShapeArtScale = std::clamp(f.GetFloat("Arpg.Mechanic.ShapeArtScale", 1.0f), 0.1f, 10.0f);
            mechShapeCirclePct = std::clamp(f.GetInt("Arpg.Mechanic.ShapeCirclePct", 75), 0, 100);
            mechHitHeight = std::clamp(f.GetFloat("Arpg.Mechanic.HitHeight", 2.5f), 0.0f, 100.0f);
            mechLayers = f.GetInt("Arpg.Mechanic.Layers", 1) != 0;
            mechLayerSpacing = std::clamp(f.GetFloat("Arpg.Mechanic.LayerSpacing", 3.3f), 1.0f, 10.0f);
            mechLayersUp = std::clamp(f.GetInt("Arpg.Mechanic.LayersUp", 2), 0, 6);
            mechLayersDown = std::clamp(f.GetInt("Arpg.Mechanic.LayersDown", 2), 0, 6);
            mechContour = f.GetInt("Arpg.Mechanic.Contour", 0) != 0;
            mechContourPct = std::clamp(f.GetInt("Arpg.Mechanic.ContourPct", 100), 0, 100);
            mechContourThickness = std::clamp(f.GetFloat("Arpg.Mechanic.ContourThickness", 0.2f), 0.05f, 2.0f);
            mechContourMax = std::clamp(f.GetInt("Arpg.Mechanic.ContourMaxPieces", 40), 0, 150);
            mechContourStep = std::clamp(f.GetFloat("Arpg.Mechanic.ContourStep", 1.0f), 0.5f, 5.0f);
            lobContour = f.GetInt("Arpg.Lob.Contour", 0) != 0;
            mechShapeLift = std::clamp(f.GetFloat("Arpg.Mechanic.ShapeLift", 0.0f), -5.0f, 10.0f);
            mechShapeOutlinePct = std::clamp(f.GetInt("Arpg.Mechanic.ShapeOutlinePct", 75), 0, 100);
            mechShapeFill = f.GetInt("Arpg.Mechanic.ShapeFill", 1) != 0;
            mechShapeFillPct = std::clamp(f.GetInt("Arpg.Mechanic.ShapeFillPct", 25), 0, 60);
            mechShapeFillLeadMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.ShapeFillLeadMs", 0), 0, 10000));
            lobShapeOutlinePct = std::clamp(f.GetInt("Arpg.Lob.ShapeOutlinePct", 75), 0, 100);
            lobShapeFillPct = std::clamp(f.GetInt("Arpg.Lob.ShapeFillPct", 25), 0, 60);
            lobPoolFillPct = std::clamp(f.GetInt("Arpg.Lob.PoolFillPct", 25), 0, 60);
            mechBoomSmall = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.BoomSmall", 60081)));
            mechBoomBig = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.BoomBig", 46419)));
            mechBoomSmallBelow = std::max(0.0f, f.GetFloat("Arpg.Mechanic.BoomSmallBelow", 4.0f));
            mechCarrierInterrupt = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.CarrierInterruptible", 24995)));
            mechCarrierSolid = uint32_t(std::max(0, f.GetInt("Arpg.Mechanic.CarrierSolid", 25150)));
            mechStunCapMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.StunCapMs", 2000), 0, 10000));
            mechStunLevel = std::clamp(f.GetInt("Arpg.Mechanic.StunLevel", 60), 1, 100);
            mechSmallOn = f.GetBool("Arpg.Mechanic.Small", true);
            mechSmallCastMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.SmallCastMs", 2500), 500, 10000));
            mechSmallSizePct = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.SmallSizePct", 60), 20, 100));
            mechSixCones = std::clamp(f.GetInt("Arpg.Mechanic.SixCones", 1), 0, 2);
            mechStarburst = f.GetBool("Arpg.Mechanic.Starburst", true);
            mechStarburstPast = std::clamp(f.GetFloat("Arpg.Mechanic.StarburstPast", 20.0f), 0.0f, 40.0f);
            mechStarburstWaveMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.StarburstWaveMs", 2500), 0, 10000));
            mechDoubleCross = f.GetBool("Arpg.Mechanic.DoubleCross", true);
            mechCrossfire = f.GetBool("Arpg.Mechanic.Crossfire", true);
            mechCrossfireWaveMs = uint32_t(std::clamp(f.GetInt("Arpg.Mechanic.CrossfireWaveMs", 2500), 0, 10000));
            mechFourTriangles = f.GetBool("Arpg.Mechanic.FourTriangles", true);
            moveOn = f.GetBool("Arpg.Move.Enabled", true);
            moveEvery = uint32_t(std::clamp(f.GetInt("Arpg.Move.Every", 3), 0, 100));
            moveMinLevel = std::clamp(f.GetInt("Arpg.Move.MinLevel", 15), 1, 90);
            movePullSpeed = std::clamp(f.GetFloat("Arpg.Move.PullSpeed", 3.5f), 0.0f, 6.0f);
            moveWindSpeed = std::clamp(f.GetFloat("Arpg.Move.WindSpeed", 2.5f), 0.0f, 6.0f);
            moveMaxSpeedPct = std::clamp(f.GetInt("Arpg.Move.MaxSpeedPct", 50), 0, 90);
            movePullSize = std::clamp(f.GetFloat("Arpg.Move.PullSize", 20.0f), 6.0f, 60.0f);
            movePushYards = std::clamp(f.GetFloat("Arpg.Move.PushYards", 12.0f), 4.0f, 30.0f);
            moveBlinkMin = std::clamp(f.GetFloat("Arpg.Move.BlinkMin", 8.0f), 4.0f, 30.0f);
            moveBlinkMax = std::clamp(f.GetFloat("Arpg.Move.BlinkMax", 15.0f), moveBlinkMin, 30.0f);
            moveHookMs = uint32_t(std::clamp(f.GetInt("Arpg.Move.HookMs", 2000), 1000, 5000));
            moveHeadwindSpeed = std::clamp(f.GetFloat("Arpg.Move.HeadwindSpeed", 3.5f), 0.0f, 6.0f);
            moveSpinSpeed = std::clamp(f.GetFloat("Arpg.Move.SpinSpeed", 2.5f), 0.0f, 6.0f);
            moveReactMs = uint32_t(std::clamp(f.GetInt("Arpg.Move.ReactMs", 2500), 1000, 5000));
            mechSmallHitPct = std::clamp(f.GetInt("Arpg.Mechanic.SmallHitPct", 50), 0, 100);
            mechReductionOn = f.GetBool("Arpg.Mechanic.Reduction", true);
            suCcTiers = f.GetString("Arpg.Superunique.CcReduction", "70,90,99");
            suCcWindowMs = uint32_t(std::clamp(f.GetInt("Arpg.Superunique.CcWindowMs", 10000), 0, 120000));
            suCcPlayerWindowMs = uint32_t(std::clamp(f.GetInt("Arpg.Superunique.CcOnPlayerWindowMs", 30000), 0, 600000));
            suCcPlayerPct = std::clamp(f.GetInt("Arpg.Superunique.CcOnPlayerPct", 50), 0, 100);
            suTestNoSpawn = f.GetBool("Arpg.Superunique.TestNoSpawn", false);
            hearthCooldownSec = std::clamp(f.GetInt("Arpg.Hearthstone.CooldownSec", 120), 0, 3600);
            taxiCatchUp = f.GetBool("Arpg.Taxi.CatchUp", true);
            startNeutralFactions = f.GetString("Arpg.Reputation.StartNeutral", "941 978");
            altCatchUp = f.GetBool("Arpg.AltCatchUp.Enable", true);
            altCatchUpStep = std::clamp(f.GetInt("Arpg.AltCatchUp.Step", 5), 1, 90);
            altCatchUpTaxi = f.GetBool("Arpg.AltCatchUp.CopyTaxi", true);
            craftCastMs = std::clamp(f.GetInt("Arpg.Craft.CastMs", 50), -1, 60000);
            scriptUldamanIronayaSealMs = std::clamp(f.GetInt("Arpg.Script.UldamanIronayaSealMs", 4000), -1, 120000);
            farmEnabled = f.GetBool("Arpg.Farm.Enable", true);
            farmArea = uint32_t(std::clamp(f.GetInt("Arpg.Farm.Area", 6039), 0, 100000));
            farmGrowMinutes = uint32_t(std::clamp(f.GetInt("Arpg.Farm.GrowMinutes", 10), 0, 10080));
            farmProblemPct = uint32_t(std::clamp(f.GetInt("Arpg.Farm.ProblemChancePct", 30), 0, 100));
            farmBurstingPct = uint32_t(std::clamp(f.GetInt("Arpg.Farm.BurstingChancePct", 5), 0, 100));
            farmPlumpPct = uint32_t(std::clamp(f.GetInt("Arpg.Farm.PlumpChancePct", 15), 0, 100));
            farmRuntyPct = uint32_t(std::clamp(f.GetInt("Arpg.Farm.RuntyChancePct", 10), 0, 100));
            farmStartPlots = uint32_t(std::clamp(f.GetInt("Arpg.Farm.StartPlots", 0), 0, 16));
            farmUpdateSeconds = uint32_t(std::clamp(f.GetInt("Arpg.Farm.UpdateSeconds", 2), 1, 60));
            farmUntilledEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.UntilledEntry", 58562), 0, 2000000));
            farmTilledEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.TilledEntry", 58563), 0, 2000000));
            farmOccupiedEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.OccupiedEntry", 60172), 0, 2000000));
            farmTillSpell = uint32_t(std::clamp(f.GetInt("Arpg.Farm.TillSpell", 111003), 0, 2000000));
            farmWaterSpell = uint32_t(std::clamp(f.GetInt("Arpg.Farm.WaterSpell", 111108), 0, 2000000));
            farmSpraySpell = uint32_t(std::clamp(f.GetInt("Arpg.Farm.SpraySpell", 115481), 0, 2000000));
            farmGrabSpell = uint32_t(std::clamp(f.GetInt("Arpg.Farm.GrabSpell", 115503), 0, 2000000));
            farmGuardSpell = uint32_t(std::clamp(f.GetInt("Arpg.Farm.GuardSpell", 115591), 0, 2000000));
            farmVirmenEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.VirmenEntry", 60039), 0, 2000000));
            farmHawkEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.HawkEntry", 60072), 0, 2000000));
            farmSquatterEntry = uint32_t(std::clamp(f.GetInt("Arpg.Farm.SquatterEntry", 60174), 0, 2000000));
            farmTillCredit = uint32_t(std::clamp(f.GetInt("Arpg.Farm.TillCredit", 59985), 0, 2000000));
            farmBagRange = float(std::clamp(f.GetInt("Arpg.Farm.BagRange", 8), 1, 40));
            warlockTankCritPct = std::clamp(f.GetInt("Arpg.Warlock.TankCritReductionPct", 6), 0, 100);
            warlockVengeanceSpPct = std::clamp(f.GetInt("Arpg.Warlock.VengeanceSpPct", 50), 0, 500);
            warlockStaminaPct = std::clamp(f.GetInt("Arpg.Warlock.TankStaminaPct", 25), 0, 200);
            warlockArmorPct = std::clamp(f.GetInt("Arpg.Warlock.TankArmorPct", 0), 0, 1000);
            warlockFuryPerPct = std::clamp(f.GetFloat("Arpg.Warlock.FuryPerPctTaken", 3.0f), 0.0f, 100.0f);
            warlockSlashHealPct = std::clamp(f.GetInt("Arpg.Warlock.SlashHealPct", 15), 0, 100);
            warlockResolveCdSec = std::clamp(f.GetInt("Arpg.Warlock.TankResolveCooldownSec", 120), 0, 3600);
            warlockGuardFury = std::clamp(f.GetInt("Arpg.Warlock.GuardFuryCost", 40), 0, 1000);
            warlockGuardMs = uint32_t(std::clamp(f.GetInt("Arpg.Warlock.GuardMs", 6000), 1000, 60000));
            warlockGuardPct = std::clamp(f.GetInt("Arpg.Warlock.GuardPct", 25), 0, 90);
            warlockAoeTauntRange = std::clamp(f.GetFloat("Arpg.Warlock.TankAoeTauntRange", 10.0f), 0.0f, 40.0f);
            warlockAoeTauntCdMs = uint32_t(std::clamp(f.GetInt("Arpg.Warlock.TankAoeTauntCdMs", 8000), 0, 600000));
            siphonFury = std::clamp(f.GetInt("Arpg.Warlock.SiphonFuryCost", 60), 0, 1000);
            siphonRange = std::clamp(f.GetFloat("Arpg.Warlock.SiphonRange", 8.0f), 1.0f, 40.0f);
            siphonSpPct = std::clamp(f.GetInt("Arpg.Warlock.SiphonSpellPowerPct", 60), 0, 1000);
            siphonBasePerLevel = std::clamp(f.GetInt("Arpg.Warlock.SiphonBasePerLevel", 8), 0, 1000);
            siphonHealPct = std::clamp(f.GetInt("Arpg.Warlock.SiphonHealPct", 30), 0, 200);
            siphonDrainGlyphPct = std::clamp(f.GetInt("Arpg.Warlock.SiphonDrainGlyphPct", 50), 0, 200);
            siphonCdMs = uint32_t(std::clamp(f.GetInt("Arpg.Warlock.SiphonCooldownMs", 1500), 0, 60000));
            siphonArt = uint32_t(std::max(0, f.GetInt("Arpg.Warlock.SiphonArt", 109198)));
            siphonEmote = uint32_t(std::max(0, f.GetInt("Arpg.Warlock.SiphonEmote", 463)));
            siphonArtRadius = std::clamp(f.GetFloat("Arpg.Warlock.SiphonArtRadius", 10.0f), 0.5f, 40.0f);
            siphonArtMs = uint32_t(std::clamp(f.GetInt("Arpg.Warlock.SiphonArtMs", 1000), 100, 10000));
            siphonRay = uint32_t(std::max(0, f.GetInt("Arpg.Warlock.SiphonRay", 910182)));
            warlockSlashRechargeMs = uint32_t(std::clamp(f.GetInt("Arpg.Warlock.SlashRechargeMs", 3000), 0, 60000));
            warlockMoltenCoreCastPct = std::clamp(f.GetInt("Arpg.Warlock.MoltenCoreCastPct", 100), 0, 100);
            warlockMoltenCoreNormalCrit = f.GetInt("Arpg.Warlock.MoltenCoreNormalCrit", 0) != 0;
            warlockImpsHideFlying = f.GetInt("Arpg.Warlock.ImpsHideFlying", 1) != 0;
            lootPetHideFlying = f.GetInt("Arpg.LootPet.HideFlying", 1) != 0;
            warlockImpThreatToOwner = f.GetInt("Arpg.Warlock.ImpThreatToOwner", 1) != 0;
            lobOn = f.GetBool("Arpg.Lob.Enabled", true);
            lobEveryMinMs = uint32_t(std::clamp(f.GetInt("Arpg.Lob.EveryMinMs", 5000), 1000, 600000));
            lobEveryMaxMs = std::max(lobEveryMinMs, uint32_t(std::clamp(f.GetInt("Arpg.Lob.EveryMaxMs", 10000), 1000, 600000)));
            lobFlightMs = uint32_t(std::clamp(f.GetInt("Arpg.Lob.FlightMs", 2500), 0, 10000));
            lobPoolMs = uint32_t(std::clamp(f.GetInt("Arpg.Lob.PoolMs", 10000), 1000, 60000));
            lobPoolRadius = std::clamp(f.GetFloat("Arpg.Lob.PoolRadius", 6.0f), 2.0f, 30.0f);
            lobTickPct = std::clamp(f.GetInt("Arpg.Lob.TickPct", 10), 0, 100);
            lobPetPct = std::clamp(f.GetInt("Arpg.Lob.PetPct", 50), 0, 100);
            lobScanMs = uint32_t(std::clamp(f.GetInt("Arpg.Lob.ScanMs", 500), 100, 2000));
            lobMissiles = f.GetString("Arpg.Lob.Missile", "910200,910201,910202,910203,910204,910205");
            lobDebuffs = f.GetString("Arpg.Lob.Debuff", "910210,910211,910212,910213,910214,910215");
            lobArt = f.GetString("Arpg.Lob.Art", "37615,30129,72217,109198,88685,6535");
            lobArtRadius = f.GetString("Arpg.Lob.ArtRadius", "10,10,10,10,10,10");
            lobMarkerArt = uint32_t(std::max(0, f.GetInt("Arpg.Lob.MarkerArt", 84999)));
            lobMarkerArtRadius = std::clamp(f.GetFloat("Arpg.Lob.MarkerArtRadius", 3.0f), 0.5f, 30.0f);
            lobMarkerRadius = std::clamp(f.GetFloat("Arpg.Lob.MarkerRadius", 3.0f), 0.5f, 30.0f);
            lobLaunchHeight = std::clamp(f.GetFloat("Arpg.Lob.LaunchHeight", 8.0f), 0.0f, 40.0f);
            lobLaunchPrepareMs = uint32_t(std::clamp(f.GetInt("Arpg.Lob.LaunchPrepareMs", 1000), 0, 5000));
            bossSkillOn = f.GetBool("Arpg.BossSkill.Enabled", true);
            bossSkillMaxLevel = std::clamp(f.GetInt("Arpg.BossSkill.MaxLevel", 60), 0, 100);
            bossSkillFirstMinMs = uint32_t(std::clamp(f.GetInt("Arpg.BossSkill.FirstMinMs", 5000), 500, 600000));
            bossSkillFirstMaxMs = std::max(bossSkillFirstMinMs, uint32_t(std::clamp(f.GetInt("Arpg.BossSkill.FirstMaxMs", 8000), 500, 600000)));
            bossSkillEveryMinMs = uint32_t(std::clamp(f.GetInt("Arpg.BossSkill.EveryMinMs", 8000), 1000, 600000));
            bossSkillEveryMaxMs = std::max(bossSkillEveryMinMs, uint32_t(std::clamp(f.GetInt("Arpg.BossSkill.EveryMaxMs", 12000), 1000, 600000)));
            bossSkillQuickPct = std::clamp(f.GetInt("Arpg.BossSkill.QuickPct", 30), 0, 100);
            bossSkillSlowPct = std::clamp(f.GetInt("Arpg.BossSkill.SlowPct", 60), 0, 100);
            bossSkillLobPct = std::clamp(f.GetInt("Arpg.BossSkill.LobPct", 5), 0, 100);
            bossSkillWithBots = f.GetBool("Arpg.BossSkill.WithBots", false);
            bossMinDamage = std::clamp(f.GetFloat("Arpg.Dungeon.BossMinDamage", 6.0f), 0.0f, 100.0f);
            bossMinDamageMaxLevel = std::clamp(f.GetInt("Arpg.Dungeon.BossMinDamageMaxLevel", 60), 0, 100);
            dungeonSpellLevelOnce = f.GetBool("Arpg.Dungeon.SpellLevelOnce", true);
            mechRange = std::clamp(f.GetFloat("Arpg.Mechanic.Range", 40.0f), 5.0f, 100.0f);
            uniqueAlertRange = std::clamp(f.GetFloat("Arpg.Superunique.AlertRange", 100.0f), 0.0f, 500.0f);
            uniqueLeaveRange = std::clamp(f.GetFloat("Arpg.Superunique.AlertLeaveRange", 350.0f), uniqueAlertRange, 2000.0f);
        }

        static bool KnownKey(std::string const& key)
        {
            for (char const* p : { "Arpg.Charms.", "Arpg.Shrine.", "Arpg.Goblin.", "Arpg.Rift.", "Arpg.Gauntlet.", "Arpg.Stacks.",
                                  "Arpg.Companion.Trainer", "Arpg.Companion.DualSpecCost", "Arpg.Professions.AllowClientAbandon",
                                  "Arpg.Companion.ProfessionCost", "Arpg.Companion.ProfessionLevel", "Arpg.Champion.Camp",
                                  "Arpg.Companion.ProfessionTrainer", "Arpg.Companion.RecipeShop",
                                  "Arpg.Superunique.MaxHealthMod", "Arpg.Superunique.Square", "Arpg.Quest.", "Arpg.Jackpot.", "Arpg.Items.NoBinding", "Arpg.Professions.AccountWide", "Arpg.Workbench.", "Arpg.Imbue.", "Arpg.Mechanic.", "Arpg.Move.", "Arpg.Superunique.AlertRange", "Arpg.Superunique.AlertLeaveRange",
                                  "Arpg.Companion.FreeRespec", "Arpg.Stations.", "Arpg.Hotfix.", "Arpg.Vow.",
                                  "Arpg.Proc.", "Arpg.Disenchant.", "Arpg.ItemLock.",
                                  "Arpg.Loot.SpecDropPct", "Arpg.Loot.ClassDropPct",
                                  "Arpg.Gather.AnySkill", "Arpg.Gather.NextTier", "Arpg.Nodes.", "Arpg.DeathKnight.", "Arpg.Shaman.", "Arpg.Rogue.", "Arpg.Loot.MaleficCasterWeightPct", "Arpg.Loot.MaterialMultMin", "Arpg.Loot.MaterialMultMax",
                                  "Arpg.Craft.YellowExtend", "Arpg.Craft.GreyExtend",
                                  "Arpg.Superunique.Cc", "Arpg.Superunique.TestNoSpawn", "Arpg.Lob.", "Arpg.Warlock.", "Arpg.Hearthstone.", "Arpg.Taxi.", "Arpg.Reputation.", "Arpg.AltCatchUp.", "Arpg.Farm.", "Arpg.Craft.", "Arpg.Script.", "Arpg.BossSkill.", "Arpg.Dungeon.BossMinDamage", "Arpg.Dungeon.SpellLevelOnce" })
                if (key.rfind(p, 0) == 0)
                    return true;
            return false;
        }
    };
}

#endif
