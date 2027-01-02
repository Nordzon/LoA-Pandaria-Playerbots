/*
 * ARPG: hook points for modules/mod_arpg (Pandaria ARPG fork). Listed in docs/CODEMAP.md "Upstream touches".
 * Each hook is a plain function pointer, null unless mod_arpg sets it, so with the module absent the core
 * behaves exactly as upstream.
 */
#ifndef TRINITY_ARPG_HOOKS_H
#define TRINITY_ARPG_HOOKS_H

#include "Define.h"

class Creature;
class Item;
class Player;
class GameObject;
struct Loot;
class Map;
class Unit;
class SpellInfo;
struct ItemTemplate;
struct TrainerSpellData;
enum class ItemPickupSourceType : uint8;

namespace ArpgHooks
{
    // ScriptMgr::OnItemPickup, before the item's own ItemScript: a player received a new item (loot, quest, craft...).
    using ItemPickupFn = void (*)(Player* player, Item* item, ItemPickupSourceType sourceType, uint32 sourceId);
    TC_GAME_API extern ItemPickupFn ItemPickup;

    // Creature::SelectLevel, after the level roll (and AutoBalance). Return 0 to keep `level`, or the level to use
    // instead; health/damage/stats are then computed for that level by SelectLevel itself.
    using CreatureLevelFn = uint8 (*)(Creature* creature, uint8 level);
    TC_GAME_API extern CreatureLevelFn CreatureLevel;

    // Creature::LoadFromDB, right after the spawn's respawn delay is read: mod_arpg may raise it (open-world minimum respawn,
    // owner 2026-12-13: 20 s respawns refilled the Badlands behind the player). Covers death and early corpse removal.
    using RespawnDelayFn = void (*)(Creature* creature, uint32& delay, uint32& delayMax);
    TC_GAME_API extern RespawnDelayFn RespawnDelay;

    // Player::_ApplyItemBonuses (not the level-scale-only pass): an equipped item's stats are applied or removed
    // (equip, unequip, login, break/repair, item-level rescale). mod_arpg adds/removes the item's affix stats.
    using ItemBonusesFn = void (*)(Player* player, Item const* item, uint8 slot, bool apply);
    TC_GAME_API extern ItemBonusesFn ItemBonuses;

    // WorldSession::HandleLootMoneyOpcode, after AutoBalance and before the money is handed out: mod_arpg may raise the
    // looted gold (gold find affixes). `gold` is the loot's whole money (shared later if the group splits it).
    using LootMoneyFn = void (*)(Player* player, uint32& gold);
    TC_GAME_API extern LootMoneyFn LootMoney;
    // True when nobody who may loot this corpse would see anything in its loot window (m64). The core counts drops it hides
    // (a recipe of another profession, the other faction's item, a used quest starter), so such a corpse stayed lootable but
    // empty. Also true for a fully looted corpse. Unsure (a group member offline, a roll running) = false. LootHandler.cpp.
    TC_GAME_API bool NothingLeftToLoot(Creature* corpse);

    // Loot::FillLoot, after the loot template (and world drops) filled `loot->items`, before group rights are set:
    // mod_arpg may swap item ids (level-appropriate loot with a zone ceiling).
    using LootFilledFn = void (*)(Loot* loot, Player* lootOwner);
    TC_GAME_API extern LootFilledFn LootFilled;

    // Vendor price of an item (WorldSession::HandleSellItemOpcode payout AND Player::AddItemToBuyBackSlot buyback price, so
    // the two always agree - no sell/buy-back gold loop). Returns the price to use; `basePrice` = template price * count.
    using ItemSellPriceFn = uint64 (*)(Item const* item, uint64 basePrice);
    TC_GAME_API extern ItemSellPriceFn ItemSellPrice;

    // AutoBalance (Maps/AutoBalanceLevelScaling.cpp ComputeCreatureMultipliers): a creature's player-count health / damage
    // multipliers before AutoBalance's floors. mod_arpg may replace them (party-size table x raid tier x solo role, m5).
    // playerCount = AutoBalance's adjusted count (bots included).
    using InstanceScaleFn = void (*)(Map* map, uint32 maxPlayers, uint32 playerCount, bool boss, float& health, float& damage);
    TC_GAME_API extern InstanceScaleFn InstanceScale;

    // Creature::LoadCreatureFromDB: true = this map gets none of its stock creatures (m83: the Gauntlet's Ragefire Chasm).
    using CreatureSpawnBlockedFn = bool (*)(Map* map);
    TC_GAME_API extern CreatureSpawnBlockedFn CreatureSpawnBlocked;
    // AutoBalance IsRelevant: true = this dungeon creature has its level and strength from mod_arpg, leave it alone (m83).
    using InstanceScaleSkipFn = bool (*)(Creature* creature);
    TC_GAME_API extern InstanceScaleSkipFn InstanceScaleSkip;
    // AutoBalance RecountPlayers: the player level the instance scales its creatures to (the highest player level).
    // mod_arpg may lower it (dungeon level selector, m5).
    using InstanceLevelFn = void (*)(Map* map, uint8& level);
    TC_GAME_API extern InstanceLevelFn InstanceLevel;

    // AutoBalance OnCreatureSelectLevel, after a dungeon creature's multipliers are set: an extra factor on its melee damage
    // (m42: soft low-level bosses get a minimum damage multiplier). originalLevel = before the level scaling.
    using InstanceBossMeleeFn = float (*)(Creature* creature, uint8 originalLevel);
    TC_GAME_API extern InstanceBossMeleeFn InstanceBossMelee;
    // AutoBalance DamageHealingMultiplier, a dungeon creature's spell without its own scaling class: returns the multiplier to
    // use (m42: the spell's own level growth is taken out - it was counted twice; the Lob's pool is exempt).
    using InstanceCreatureSpellFn = float (*)(SpellInfo const* spell, bool healing, uint8 originalLevel, uint8 level, float multiplier);
    TC_GAME_API extern InstanceCreatureSpellFn InstanceCreatureSpell;
    // AuctionHouseBotSeller::AddNewAuctions, after the seller created and priced a new listing: mod_arpg may roll affixes
    // on it and raise its prices (living auction house, m7).
    using AuctionBotItemFn = void (*)(Item* item, uint32& buyout, uint32& bid);
    TC_GAME_API extern AuctionBotItemFn AuctionBotItem;
    // Spell::DoCreateItem, before the item is made: mod_arpg may swap a crafted piece of gear for its typed blank base.
    using CraftedItemFn = uint32 (*)(Player* player, uint32 spellId, uint32 itemId);
    TC_GAME_API extern CraftedItemFn CraftedItem;
    // Player::SatisfyQuestClass, when the quest's class mask doesn't include the player's class: mod_arpg may still allow
    // it (new race/class pairs borrow their starting zone's Warrior quests, m6-start-quests). Return true to allow.
    using QuestClassAllowedFn = bool (*)(Player const* player, uint32 questId);
    TC_GAME_API extern QuestClassAllowedFn QuestClassAllowed;
    // Player::SatisfyQuestPreviousQuest / SatisfyQuestDependentPreviousQuests, when a prerequisite is not done: mod_arpg
    // returns true when every missing prerequisite of questId is a breadcrumb it credits on accept (quest pass 27).
    using QuestPrereqSkippableFn = bool (*)(Player const* player, uint32 questId);
    TC_GAME_API extern QuestPrereqSkippableFn QuestPrereqSkippable;
    // Player::SetSkill: every skill add / change / removal (old value 0 = learned, new value 0 = removed). mod_arpg logs
    // profession changes (m9-stacks-trainer, owner 2026-11-28: professions went missing).
    using SkillChangedFn = void (*)(Player* player, uint32 skill, uint32 oldValue, uint32 newValue);
    TC_GAME_API extern SkillChangedFn SkillChanged;
    // Player::LoadFromDB: upstream drops a Polearms skill the race / class table doesn't list; true = keep it (mod_arpg any-weapon
    // rule: dropping it would take an equipped polearm off at every login).
    using KeepWeaponSkillFn = bool (*)(Player* player);
    TC_GAME_API extern KeepWeaponSkillFn KeepWeaponSkill;
    // CMSG_UNLEARN_SKILL (the client's "abandon profession"): return false to refuse it.
    using UnlearnSkillAllowedFn = bool (*)(Player* player, uint32 skill);
    TC_GAME_API extern UnlearnSkillAllowedFn UnlearnSkillAllowed;
    // SendTrainerList / HandleTrainerBuySpellOpcode: the trainer spells a creature offers this player (null = its own). mod_arpg
    // serves profession trainer lists from the companion (m10-companion-professions; npc_trainer ignores entries >= 200000).
    using TrainerSpellsFn = TrainerSpellData const* (*)(Player* player, Creature* trainer);
    TC_GAME_API extern TrainerSpellsFn TrainerSpells;
    // Spell::CanOpenLock when the player's gathering skill is below the lock's requirement: return true to let the attempt
    // through anyway (mod_arpg: gather anywhere; Spell::EffectOpenLock then gives no loot but still the skill-up).
    using GatherUnderskilledFn = bool (*)(Unit* caster, uint32 skillId, int32 skillValue, int32 reqSkillValue);
    TC_GAME_API extern GatherUnderskilledFn GatherUnderskilled;
    // Spell::CheckCast skinning: return false to skip the core's "orange" failure roll (SPELL_FAILED_TRY_AGAIN) - mod_arpg
    // Arpg.Gather.NoFail (owner 2026-12-03: "remove any failures").
    using GatherCanFailFn = bool (*)(Unit* caster, uint32 skillId);
    TC_GAME_API extern GatherCanFailFn GatherCanFail;
    // Spell::prepare after the cast time is computed: mod_arpg sets the Superunique ground-mechanic carrier casts to
    // Arpg.Mechanic.CastMs (the cast bar the player reacts to).
    using CastTimeFn = void (*)(Unit* caster, uint32 spellId, int32& castTime);
    TC_GAME_API extern CastTimeFn CastTime;
    // Player::UpdateCraftSkill: the recipe's yellow (min) and grey (max) skill values before the skill-up chance is taken;
    // mod_arpg widens them (owner 2026-11-28: "one recipe to jump several skill levels").
    using CraftSkillRangeFn = void (*)(Player* player, uint32 spellId, uint32& yellow, uint32& grey);
    TC_GAME_API extern CraftSkillRangeFn CraftSkillRange;
    // Player::SendLoot LOOT_DISENCHANTING: the disenchant loot id to fill (gets the item's own). mod_arpg (m25): below the
    // item's skill requirement the best disenchant row your Enchanting skill allows (catch-up materials).
    // m26 item locks: true = the player locked this item (ArpgLock addon). Item::CanBeTraded (mail, auction, trade, guild
    // bank), destroy, sell and disenchant refuse it; equipping, gems, enchants and Imbue still work.
    using ItemLockedFn = bool (*)(Item const* item);
    TC_GAME_API extern ItemLockedFn ItemLocked;
    using DisenchantLootIdFn = uint32 (*)(Player* player, Item* item, uint32 lootId);
    TC_GAME_API extern DisenchantLootIdFn DisenchantLootId;
    // Unit::UpdateSpeed: a final multiplier for run / swim / flight speed after the aura bonuses (mounted too, stacks with
    // everything); mod_arpg's movement speed affixes (owner 2026-11-29: "make of Speed work at all times and stack").
    using SpeedMultiplierFn = float (*)(Unit* unit);
    TC_GAME_API extern SpeedMultiplierFn SpeedMultiplier;

    // npc_escortAI / SmartAI, when a path starts for a player and every half second on it: sets the NPC's run speed and returns true if
    // mod_arpg paces this escort (the AI then runs, whatever the script says); EscortPaceEnd puts the speed back (m84).
    using EscortPaceFn = bool (*)(Creature* npc, Player* player, uint32 quest, bool smart);
    TC_GAME_API extern EscortPaceFn EscortPace;
    using EscortPaceEndFn = void (*)(Creature* npc);
    TC_GAME_API extern EscortPaceEndFn EscortPaceEnd;

    // PlayerTaxi::InitTaxiNodesForLevel (every create, login and level-up): the class rule that gives Death Knights every
    // old-continent flight path (made for level-55 DKs). Return false to skip it (mod_arpg: DKs start at level 1, m15c).
    using ClassTaxiNodesFn = bool (*)(uint32 chrClass);
    TC_GAME_API extern ClassTaxiNodesFn ClassTaxiNodes;

    // HandlePlayerLogin, SMSG_HOTFIX_INFO: the date sent for a hotfix_data row (stored = its hotfixDate). The 5.4.8 client asks
    // for a record only when this date is newer than its own cache; mod_arpg sends the login time so a client cache that lost
    // our custom item records ("?" icons) heals itself at the next login (m11f-hotfix-fresh, owner 2026-12-03).
    using HotfixTimestampFn = uint32 (*)(uint32 stored);
    TC_GAME_API extern HotfixTimestampFn HotfixTimestamp;

    // Player::Update, Unit::AttackerStateUpdate, Spell::HandleAfterCast: true = this unit keeps swinging while it casts or
    // channels, and a finished cast does not reset its swing timer (mod_arpg Vow "Battle Caster", m17).
    using SwingWhileCastingFn = bool (*)(Unit* unit);
    TC_GAME_API extern SwingWhileCastingFn SwingWhileCasting;

    // Unit::DealMeleeDamage / Unit::DealSpellDamage, before the damage is dealt: a hit with its outcome (crit, blocked
    // amount; spell = null for white hits). mod_arpg Vows: Pyre (crits explode), Phalanx (blocks strike back) - m17.
    using HitDealtFn = void (*)(Unit* attacker, Unit* victim, uint32 damage, bool crit, uint32 blocked, SpellInfo const* spell);
    TC_GAME_API extern HitDealtFn HitDealt;

    // Same two places: a hit that landed, with its damage before armor and absorbs (melee) / before absorbs, resists and
    // blocks (spells). mod_arpg warlock tank Vengeance (m20b: built from the unmitigated hit, like the other tanks).
    using HitTakenFn = void (*)(Unit* attacker, Unit* victim, uint32 unmitigated, SpellInfo const* spell);
    TC_GAME_API extern HitTakenFn HitTaken;

    // LFGMgr::JoinLfg, a player joining alone: true = solo (owner 2026-12-08: "queue dungeons solo so I don't have to travel"):
    // an instant proposal for this player alone instead of the queue; teleport in / out and the way back as any LFG group.
    using LfgSoloFn = bool (*)(Player* player);
    TC_GAME_API extern LfgSoloFn LfgSolo;
    // LFGMgr::JoinLfg, first thing: may change the roles a player joins with (the 5.4.8 client strips Tank from a warlock's roles,
    // so mod_arpg puts it back when ArpgUI's Tank box is ticked; owner 2026-12-08).
    using LfgRolesFn = void (*)(Player* player, uint8& roles);
    TC_GAME_API extern LfgRolesFn LfgRoles;
    // GameObject dynamic flags for a player: true = a spellcaster object (type 22) sparkles for this player (its spell summons a
    // monster an open quest still needs - Bad Corn, Rotten Apple; owner 2026-12-08 "extremely hard to see").
    using GoQuestSparkleFn = bool (*)(GameObject const* go, Player* player);
    TC_GAME_API extern GoQuestSparkleFn GoQuestSparkle;
    // GameObject::LoadGameObjectFromDB: the entry this spawn is created with (m63-level-nodes: herb and ore nodes of the players'
    // level in upscaled zones). Return `entry` to keep it.
    using SpawnEntryFn = uint32 (*)(Map* map, uint32 spawnId, uint32 entry, uint32 phaseMask, float x, float y, float z);
    TC_GAME_API extern SpawnEntryFn GoSpawnEntry;
    // WorldSession::SendLearnNewTaxiNode, after a flight master taught a new path (m22-flight-catchup: mod_arpg adds the paths of
    // the lower-level zones on that continent).
    using TaxiNodeLearnedFn = void (*)(Player* player, uint32 node);
    TC_GAME_API extern TaxiNodeLearnedFn TaxiNodeLearned;
    // A stock instance script's wait (ms) by name, so mod_arpg can shorten it from arpg.conf (owner 2026-12-12: Uldaman's
    // Ironaya seal "uldaman_ironaya_seal" waited 27 s after a few seconds of animation). Returns def when not overridden.
    using ScriptTimerMsFn = uint32 (*)(char const* name, uint32 def);
    TC_GAME_API extern ScriptTimerMsFn ScriptTimerMs;
    // Gossip hello / quest giver hello: true = opening the NPC counts as "speak to" (QUEST_OBJECTIVE_TALKTO; upstream credits
    // that only from a spell click, so 25 "Speak to X" objectives could not be done; q4 quest pass 6, Arpg.Quest.TalkOnHello).
    using TalkOnHelloFn = bool (*)(Player* player, Creature* creature);
    TC_GAME_API extern TalkOnHelloFn TalkOnHello;
    // WorldSession::HandleSocketOpcode (m24-exotic-crafting): SocketGems runs after the core's socket checks, before any gem
    // is destroyed (gems[i] = the gem going into socket i or null): false = refuse the whole socketing (mod_arpg's own
    // Unique-Equipped check per exotic effect; it keeps the gems' rolls). SocketGemsDone runs after the new gem enchants
    // are on the item.
    using SocketGemsFn = bool (*)(Player* player, Item* target, Item* const* gems);
    TC_GAME_API extern SocketGemsFn SocketGems;
    using SocketGemsDoneFn = void (*)(Player* player, Item* target);
    TC_GAME_API extern SocketGemsDoneFn SocketGemsDone;

    // Item::IsFitToSpellRequirements, when the weapon's subclass is not in the spell's mask: true = it fits anyway
    // (mod_arpg Vow "Gunslinger", m17: abilities that need a bow / gun / crossbow work with a melee weapon).
    using WeaponFitsSpellFn = bool (*)(Player* owner, ItemTemplate const* proto, SpellInfo const* spell);
    TC_GAME_API extern WeaponFitsSpellFn WeaponFitsSpell;

    // Spell::CheckCast, right after the "not in combat" check: true = refuse this spell in combat here although its data allows
    // it (m82: mounts work in combat, but flying ones not in dungeons and none in battlegrounds).
    using CombatCastBlockedFn = bool (*)(Unit* caster, SpellInfo const* spell);
    TC_GAME_API extern CombatCastBlockedFn CombatCastBlocked;

    // Spell::CheckRange, after the range spell mods: lowers the spell's maximum range (mod_arpg Vow "Gunslinger", m17: shots
    // fired with a melee weapon reach only Arpg.Vow.GunslingerRange yards - owner 2026-12-04: a melee hunter).
    using SpellMaxRangeFn = void (*)(Unit* caster, SpellInfo const* spell, float& maxRange);
    TC_GAME_API extern SpellMaxRangeFn SpellMaxRange;

    // Spell::CheckCast "must be behind the target": true = this caster may use the spell from any side (mod_arpg Vow
    // "Flanker", m17b: Backstab / Shred work although a monster faces you).
    using IgnoreBehindFn = bool (*)(Unit* caster, SpellInfo const* spell);
    TC_GAME_API extern IgnoreBehindFn IgnoreBehind;

    // Unit::ModifyPower, before a GAIN is applied (dVal > 0): may raise it (mod_arpg Vow "Overdrive", m17b: more rage,
    // energy, focus, runic power). Power is the core's Powers value.
    using PowerGainFn = void (*)(Unit* unit, int32 power, int32& dVal);
    TC_GAME_API extern PowerGainFn PowerGain;

    // Player::UpdateRuneRegen: a multiplier on the rune refresh rate (1 = unchanged; mod_arpg Vow "Overdrive", m17b).
    using RuneRegenRateFn = float (*)(Player* player);
    TC_GAME_API extern RuneRegenRateFn RuneRegenRate;

    // Spell::TakePower, before the cost is taken: may lower `cost` and charge something else instead (mod_arpg Vow
    // "Blood Magic", m17b: half of a mana cost is paid with health).
    using SpellPowerCostFn = void (*)(Unit* caster, SpellInfo const* spell, int32 power, int32& cost);
    TC_GAME_API extern SpellPowerCostFn SpellPowerCost;

    // Spell::EffectInterruptCast, before ProhibitSpellSchool: may shorten the school lockout an interrupt puts on `victim`
    // (mod_arpg m18: Superuniques' crowd-control resistance - the interrupt itself always works).
    using InterruptLockoutFn = void (*)(Unit* victim, int32& durationMs);
    TC_GAME_API extern InterruptLockoutFn InterruptLockout;

    // Spell::DoAllEffectOnLaunchTarget, crit decision per target (after isSpellCrit): may change `crit` (mod_arpg m20c: a
    // Soul Fire cast instantly through Molten Core rolls an ordinary crit instead of always critting). castTimeMs = m_casttime.
    using SpellCritRollFn = void (*)(Unit* caster, Unit* target, SpellInfo const* spell, int32 castTimeMs, bool& crit);
    TC_GAME_API extern SpellCritRollFn SpellCritRoll;

    // Unit::GetUnitBlockChance (before its "no block while casting" rule) and Player::UpdateBlockPercentage (character sheet):
    // true = `chance` is this player's block chance in % (mod_arpg m40 Shield Guard: any non-tank with a shield blocks).
    using BlockChanceFn = bool (*)(Player const* player, float& chance);
    TC_GAME_API extern BlockChanceFn BlockChance;
    // End of Unit::GetUnitCriticalChance: may change `attacker`'s melee / ranged crit chance (%) against `victim` (m40).
    using CritTakenFn = void (*)(Unit const* attacker, Unit const* victim, float& crit);
    TC_GAME_API extern CritTakenFn CritTaken;
    // Unit::GetPPMProcChance: a factor on a procs-per-minute chance (m50: Maelstrom Weapon with a shield). 1 = unchanged.
    using ProcPpmFactorFn = float (*)(Unit const* unit, SpellInfo const* proc);
    TC_GAME_API extern ProcPpmFactorFn ProcPpmFactor;
    // spell_sha_lava_lash without an off-hand weapon (m50): bit 1 = the main hand counts as the off hand (Flame Shock spread and
    // damage bonuses), bit 2 = the shield counts as carrying Flametongue.
    using LavaLashNoOffhandFn = uint32 (*)(Player const* player);
    TC_GAME_API extern LavaLashNoOffhandFn LavaLashNoOffhand;
    // The main weapon stands in for a missing off-hand weapon (mod_arpg m78: rogue with a shield): the factor on the off-hand damage,
    // 0 = no. spell = the off-hand ability that asks for the weapon (Spell::CheckItems), nullptr = damage, procs, swing speed.
    using OffhandStandInFn = float (*)(Player const* player, SpellInfo const* spell);
    TC_GAME_API extern OffhandStandInFn OffhandStandIn;
    // End of Unit::AttackerStateUpdate: a player's main-hand auto attack (no extra attack) landed on `victim` (m78 shield strike).
    using MainSwingLandedFn = void (*)(Player* player, Unit* victim);
    TC_GAME_API extern MainSwingLandedFn MainSwingLanded;
    // SpellHistory: the time a spent spell charge takes to come back, in ms (mod_arpg m66: cooldown affixes shorten it).
    using ChargeRegenFn = void (*)(Player* player, uint32& regenMs);
    TC_GAME_API extern ChargeRegenFn ChargeRegen;
}

#endif
