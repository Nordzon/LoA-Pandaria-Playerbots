// mod_arpg entry point: Pandaria ARPG layer (see docs/SPEC.md). Called by the generated modules/ModulesLoader.cpp.
#include "Character/WarlockTank.h"
#include "Character/Bodyguard.h"
#include "Character/Hearthstone.h"
#include "Items/Stacks.h"
#include "Items/Binding.h"
#include "Character/AccountProfessions.h"
#include "Loot/Workbench.h"
#include "Loot/Exotic.h"
#include "Loot/ItemLocks.h"
#include "Loot/Jackpot.h"
#include "Loot/Stations.h"
#include "Items/HotfixFresh.h"
#include "Character/Vows.h"
#include "Character/Difficulty.h"
#include "Character/ProfessionGuard.h"
#include "Character/ProfessionShop.h"
#include "Character/Gathering.h"
#include "Character/LevelNodes.h"
#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"
#include "Loot/PersonalLoot.h"
#include "Loot/NativeEnchants.h"
#include "Loot/AffixRoller.h"
#include "Loot/AffixStats.h"
#include "Loot/AffixEffects.h"
#include "Loot/ZoneLevels.h"
#include "Loot/Substitution.h"
#include "Loot/BossPity.h"
#include "Loot/Uniques.h"
#include "Loot/UniqueEffects.h"
#include "Monsters/Champions.h"
#include "Monsters/Superuniques.h"
#include "Monsters/Mechanics.h"
#include "Loot/Potions.h"
#include "Paragon/Paragon.h"
#include "Dungeons/InstanceScaling.h"
#include "Dungeons/LfgSolo.h"
#include "World/QuestSparkle.h"
#include "World/FlightCatchUp.h"
#include "World/Farm.h"
#include "World/QuestCredit.h"
#include "World/EscortPace.h"
#include "World/QuestBreadcrumbs.h"
#include "Loot/LootPet.h"
#include "Character/AnyWeapon.h"
#include "Character/ShieldGuard.h"
#include "Loot/DamageWards.h"
#include "Loot/SpellMight.h"
#include "Character/SwingLog.h"
#include "Character/AbilityAttack.h"
#include "Character/AnyWeaponSkills.h"
#include "Character/IndoorMounts.h"
#include "Character/Enhancement.h"
#include "Character/ShieldRogue.h"
#include "Character/FlyingPets.h"
#include "Character/StartQuests.h"
#include "Character/StartReputation.h"
#include "Loot/AffixDisplayRepair.h"
#include "Loot/Crafting.h"
#include "Loot/MountShop.h"
#include "Bots/BotItemScore.h"
#include "Loot/AuctionRolls.h"
#include "Loot/LootBeam.h"
#include "Loot/Blanks.h"
#include "Loot/QuestChainRewards.h"
#include "Loot/QuestEssence.h"
#include "Character/DeathKnight.h"
#include "Charms/Charms.h"
#include "World/Shrines.h"
#include "Monsters/TreasureGoblin.h"
#include "Dungeons/Rifts.h"
#include "Dungeons/Gauntlet.h"
#include "Dungeons/BossSkills.h"
#include "Commands/M9Commands.h"

#include "Chat.h"
#include "Player.h"
#include "ScriptMgr.h"

void AddSC_arpg_commandscript();

namespace
{
    class ArpgWorldScript : public WorldScript
    {
    public:
        ArpgWorldScript() : WorldScript("arpg_world") { }

        // Startup and ".reload config": (re)read arpg.conf.
        void OnConfigLoad(bool /*reload*/) override
        {
            std::string msg;
            sArpgConfig.Load(msg);
        }

        // DBC stores are loaded by now.
        void OnStartup() override
        {
            Arpg::Loot::BuildNativeEnchants();
            Arpg::Loot::LoadAffixData();
            Arpg::Loot::CleanOrphanAffixes();
            Arpg::Loot::LoadEffectData();   // m24: proc ranks first - LoadStatCache migrates old proc lines with them
            Arpg::Loot::LoadStatCache();
            Arpg::Loot::LoadZoneLevels();
            Arpg::Loot::LoadSubstitutionIndex();
            Arpg::Loot::LoadUniques();
            Arpg::Monsters::LoadChampionData();
            Arpg::Monsters::LoadSuperuniqueData();
            Arpg::Monsters::LoadMechanicData();
            Arpg::Character::LoadWarlockData();
            Arpg::Loot::LoadPotionData();
            Arpg::Dungeons::LoadInstanceData();
            Arpg::Loot::LoadCompanionModels();
            Arpg::Loot::LoadMountShop();
            Arpg::Loot::LoadBlanks();
            Arpg::Loot::LoadQuestChainRewards();
            Arpg::Character::LoadDeathKnight();
            TC_LOG_INFO("server.loading", "mod_arpg: %s", Arpg::Scaling::LoadNamedQuestMobs().c_str());   // m38
            Arpg::Character::ApplyAnyWeaponSkills();
            TC_LOG_INFO("server.loading", "mod_arpg: %s", Arpg::Character::ApplyIndoorMounts().c_str());   // m37
            Arpg::Character::LoadStartQuests();
            Arpg::World::LoadQuestBreadcrumbs();
            Arpg::Charms::LoadCharmData();
            Arpg::Charms::LoadBagTiers();
            Arpg::World::LoadShrineData();
            Arpg::World::LoadQuestCredit();
            TC_LOG_INFO("server.loading", "mod_arpg: %s", Arpg::World::LoadEscortPace().c_str());   // m84
            Arpg::World::LoadFarmData();
            Arpg::Dungeons::LoadRiftData();
            TC_LOG_INFO("server.loading", "mod_arpg: %s", Arpg::Dungeons::LoadGauntletData().c_str());   // m83
            Arpg::Items::ApplyStacks();
            Arpg::Items::ApplyNoBinding();
            Arpg::Loot::LoadWorkbench();
            Arpg::Loot::LoadExotic();       // m24 exotic gems / enchants
            Arpg::Loot::LoadStations();
            Arpg::Character::LoadVows();
            Arpg::Character::LoadProfessionShop();
            Arpg::Character::LoadGatherNodes();
            Arpg::Character::LoadLevelNodes();
            Arpg::Loot::LoadItemLocks();   // m26
        }
    };
}

void AddSC_mod_arpg()
{
    new ArpgWorldScript();
    Arpg::Scaling::Install();
    Arpg::Loot::InstallPickupHook();
    Arpg::Loot::InstallAffixStats();
    Arpg::Loot::InstallExotic();
    Arpg::Loot::InstallItemLocks();   // m26 item locks
    Arpg::Loot::InstallSpellMight();   // m69 Malefic: before the effects, so leech and procs see the raised damage
    Arpg::Loot::InstallAffixEffects();
    Arpg::Loot::InstallSubstitution();
    Arpg::Loot::InstallBossPity();
    Arpg::Monsters::InstallChampions();
    Arpg::Monsters::InstallSuperuniques();
    Arpg::Monsters::InstallMechanics();   // m13: ground mechanics (cast-time hook, carrier spell script)
    Arpg::Character::InstallHearthstone();  // m21: Hearthstone cooldown 1 min
    Arpg::Character::InstallWarlockTank();  // m20: Dark Apotheosis gets the tanks' crit passive (Demonic Hide)
    Arpg::Loot::InstallPotions();
    Arpg::Paragon::InstallParagon();
    Arpg::Dungeons::InstallInstanceScaling();
    Arpg::Dungeons::InstallBossSkills();       // m42: Superunique skills, damage floor and spell growth for dungeon bosses
    Arpg::Dungeons::InstallLfgSolo();          // owner 2026-12-08: Dungeon Finder alone, no travel
    Arpg::World::InstallQuestSparkle();        // owner 2026-12-08: quest summon objects (Bad Corn) sparkle
    Arpg::World::InstallFlightCatchUp();       // m22: a new flight path brings the lower zones' paths
    Arpg::World::InstallEscortPace();          // m84: escorted quest NPCs run at the player's speed
    Arpg::World::InstallQuestCredit();         // q4: dummy quest spells give their kill credit
    Arpg::World::InstallQuestBreadcrumbs();    // quest pass 27: missing breadcrumbs never gate a quest
    Arpg::World::InstallFarm();                // q5: Sunsong Ranch farm
    Arpg::Loot::InstallLootPet();
    Arpg::Character::InstallFlyingPets();   // m47
    Arpg::Loot::InstallBlanks();
    Arpg::Loot::InstallQuestChainRewards();
    Arpg::Loot::InstallQuestEssence();          // m70: Salvaged Essence per quest, back pay at login
    Arpg::Character::InstallDeathKnight();        // m15: Death Knights from level 1   // m14: 3+ quest chain ends give a scaled blue/epic blank
    Arpg::Character::InstallAnyWeapon();
    Arpg::Character::InstallShieldGuard();      // m40: a shield protects everyone, shieldless tanks too
    Arpg::Loot::InstallDamageWards();           // m41: of the Bulwark / of Spellbane (after InstallChampions)
    Arpg::Character::InstallAbilityAttack();    // c2-swing-log: melee abilities start the auto-attack server-side
    Arpg::Character::InstallSwingLog();         // c2-swing-log: attack / equip packets to the server log
    Arpg::Character::InstallStartQuests();
    Arpg::Character::InstallStartReputation();   // m68: Mag'har / Kurenai talk from the start
    Arpg::Loot::InstallAffixDisplayRepair();
    Arpg::Loot::InstallCatalystDrops();
    Arpg::Bots::InstallBotItemScore();
    Arpg::Loot::InstallAuctionRolls();
    Arpg::Loot::InstallLootBeam();
    Arpg::Character::InstallProfessionGuard();    // m9-stacks-trainer: refuse the client abandon, log changes
    Arpg::Character::InstallProfessionShop();     // m10: companion profession trainers + recipe shop
    Arpg::Items::InstallNoBinding();               // no soulbound (2026-11-29)
    Arpg::Character::InstallAccountProfessions();  // professions shared across an account (2026-11-30)
    Arpg::Character::InstallLevelNodes();         // herb / ore nodes, leather and cloth of the level in upscaled zones
    Arpg::Character::InstallGathering();          // gather at any skill (failed = skill-up only), 2-4x materials
    Arpg::Charms::InstallCharms();        // m9: charm drops are kill extras (before the planner)
    Arpg::World::InstallShrines();
    Arpg::Loot::InstallStations();
    Arpg::Items::InstallHotfixFresh();
    Arpg::Character::InstallVows();
    Arpg::Character::InstallEnhancement();   // m49 weapon scaling, m50 shield (after InstallVows: chains its HitDealt hook)
    Arpg::Character::InstallShieldRogue();   // m78 (chains HitDealt, for the tests' event log only)
    Arpg::Loot::InstallUniqueEffects();      // m52: cast / block / kill / dodge powers (after InstallEnhancement: chains HitDealt)
    Arpg::Character::InstallDifficulty();   // m35: personal difficulty, Champion mode, tier
    Arpg::Character::InstallBodyguard();
    Arpg::Monsters::InstallTreasureGoblins();
    Arpg::Dungeons::InstallRifts();
    Arpg::Dungeons::InstallGauntlet();
    Arpg::Loot::InstallJackpot();       // m77: any kill may drop one more item (after Superunique / boss Uniques, before the planner)
    Arpg::Loot::InstallLootPlanner();   // plans corpse loot after the others added items and pity
    Arpg::Loot::InstallPersonalLoot();  // last kill script (m8): friends' own loot, after every extra was queued
    AddSC_arpg_commandscript();
    AddSC_arpg_m9_commandscript();
}
