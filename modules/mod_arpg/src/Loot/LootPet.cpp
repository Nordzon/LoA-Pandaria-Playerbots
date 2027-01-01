#include "Loot/LootPet.h"
#include "Loot/Workbench.h"
#include "Loot/Stations.h"
#include "Character/Vows.h"
#include "Character/AltCatchUp.h"
#include "Character/FlyingPets.h"
#include "Dungeons/Rifts.h"
#include "Dungeons/Gauntlet.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "DatabaseEnv.h"
#include "LootMgr.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "Item.h"
#include "Mail.h"
#include "Loot/AffixRoller.h"
#include "Loot/AffixEffects.h"
#include "Core/AffixEffects.h"
#include "Chat.h"
#include "ScriptedGossip.h"
#include "Loot/Blanks.h"
#include "Charms/Charms.h"
#include "Bag.h"
#include "ObjectMgr.h"
#include "LFGMgr.h"
#include "Character/ProfessionGuard.h"
#include "Character/ProfessionShop.h"
#include "World.h"
#include "Group.h"
#include "Loot/Crafting.h"
#include "Loot/Salvage.h"
#include "Loot/MountShop.h"
#include "WorldSession.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"

#include "MoveSpline.h"

#include <algorithm>
#include <set>
#include <cmath>
#include <cstdio>
#include <list>
#include <deque>
#include <mutex>
#include <unordered_map>

namespace
{
    uint32 const PetEntry = 1000001;   // below 1,048,576: a MoP creature GUID carries only 20 bits of the entry

    struct PetState
    {
        bool loaded = false;
        bool on = false;
        uint64 pet = 0;                 // creature guid
        std::deque<uint64> queue;       // corpses to visit
        uint64 target = 0;
        uint32 moveStart = 0;
        uint32 lastTick = 0;
        uint32 looted = 0;              // corpses emptied (since login)
        uint32 returnStart = 0;         // walking back to its spot beside the player after looting (0 = not)
        uint32 lastScan = 0;            // last corpse scan (ScanCorpses)
        std::deque<uint64> done;        // corpses already visited (quest items stay for the player: never queued again)
    };

    bool Queued(PetState const& st, uint64 guid)
    {
        return st.target == guid || std::find(st.queue.begin(), st.queue.end(), guid) != st.queue.end() ||
            std::find(st.done.begin(), st.done.end(), guid) != st.done.end();
    }

    std::mutex g_lock;
    std::unordered_map<uint32, PetState> g_state;   // player guid -> state
    std::vector<std::pair<uint32, std::pair<uint32, std::string>>> g_models;   // id -> (display, name), in order
    std::unordered_map<uint32, uint32> g_chosenModel;   // player guid -> model id

    uint32 DisplayOf(uint32 modelId)
    {
        for (auto const& m : g_models)
            if (m.first == modelId)
                return m.second.first;
        return 0;
    }

    uint32 ChosenModel(uint32 guid)
    {
        auto it = g_chosenModel.find(guid);
        if (it != g_chosenModel.end())
            return it->second;
        uint32 id = 0;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT model_id FROM character_arpg_companion WHERE guid = %u", guid))
            id = r->Fetch()[0].GetUInt8();
        g_chosenModel[guid] = id;
        return id;
    }

    PetState& State(uint32 guid)
    {
        PetState& s = g_state[guid];
        if (!s.loaded)
        {
            s.loaded = true;
            if (QueryResult r = CharacterDatabase.PQuery("SELECT enabled FROM character_arpg_lootpet WHERE guid = %u", guid))
                s.on = r->Fetch()[0].GetUInt8() != 0;
        }
        return s;
    }

    void Despawn(Player* p, uint64 guid)
    {
        if (Creature* c = guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(guid)) : nullptr)
            c->DespawnOrUnsummon();
    }

    // Follow distance behind the player (owner 2026-12-06: trails a little, like a Voidwalker; was 2 yd).
    float const FollowDist = 3.0f;

    // To a corpse and back: its own fast loot speed (or the player's, when faster).
    void LootSpeed(Player* p, Creature* pet)
    {
        float const want = std::max(pet->GetCreatureTemplate()->speed_run, p->GetSpeedRate(MOVE_RUN));
        if (std::fabs(pet->GetSpeedRate(MOVE_RUN) - want) > 0.01f)
            pet->SetSpeed(MOVE_RUN, want);
    }

    Creature* Summon(Player* p)
    {
        Position pos = p->GetNearPosition(FollowDist, float(M_PI) * 0.75f);
        TempSummon* c = p->SummonCreature(PetEntry, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!c)
            return nullptr;
        c->SetFaction(p->GetFaction());
        uint32 display = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            display = DisplayOf(ChosenModel(p->GetGUID().GetCounter()));
        }
        if (display)
        {
            c->SetDisplayId(display);
            c->SetNativeDisplayId(display);
        }
        c->GetMotionMaster()->MoveFollow(p, FollowDist, float(M_PI) * 0.75f);
        return c;
    }

    // Free-for-all items (one copy per player) are tracked per player, not on the item. `own` = this player's entry, null when
    // the item is not listed for them. False = nothing to take: already taken, or not theirs (the other faction's quest starter,
    // a world drop they did not roll). 2026-12-26: Horde players were given Warbringer Arix'Amal's Alliance-only Missive; it was
    // never counted for them, so the count of what is left reached 0 and the corpse closed with the quest key still on it.
    bool MayTake(Player* p, Creature* corpse, uint8 slot, QuestItem*& own)
    {
        own = nullptr;
        LootItem& li = corpse->loot.items[slot];
        if (li.is_looted || li.currency || li.is_blocked)
            return false;
        // Only what the loot window would show (m64). An item with a condition is shown when the core noted it for the player at
        // the kill; one it did not note (Minion's Scourgestone without the Argent Dawn Commission) is not counted either: taking
        // it wrapped unlootedCount to 255 and the empty corpse stayed lootable. Without a condition the item's own rules decide
        // (other faction, a recipe of another profession, a used quest starter).
        if (!li.freeforall && li.conditions.empty())
            return li.AllowedForPlayer(p, corpse);
        if (!li.freeforall)
        {
            QuestItem* cond = nullptr;
            return corpse->loot.LootItemInSlot(slot, p, nullptr, nullptr, &cond) && cond;
        }
        QuestItem* ffa = nullptr;
        QuestItem* personal = nullptr;
        if (!corpse->loot.LootItemInSlot(slot, p, nullptr, &ffa, nullptr, nullptr, &personal))
            return false;
        own = personal ? personal : ffa;
        return own || (!li.is_world_drop && li.AllowedForPlayer(p, corpse));
    }

    // Moves the corpse's gold and items to the player (core store path: affixes, planned names, loot filter, quest items).
    void Transfer(Player* p, Creature* corpse)
    {
        ::Loot& loot = corpse->loot;
        uint32 gold = loot.gold;
        if (gold)
        {
            if (ArpgHooks::LootMoney)
                ArpgHooks::LootMoney(p, gold);   // gold find affixes, as with the core's money looting
            p->ModifyMoney(int64(gold));
            loot.gold = 0;
        }
        uint32 items = 0;
        ObjectGuid const oldLoot = p->GetLootGUID();
        p->SetLootGUID(corpse->GetGUID());
        for (uint8 i = 0; i < uint8(loot.items.size()); ++i)
        {
            QuestItem* own = nullptr;
            if (!MayTake(p, corpse, i, own))
                continue;
            auto const before = loot.unlootedCount;
            p->StoreLootItem(i, &loot, corpse);
            if (loot.unlootedCount == before)
                continue;   // refused
            ++items;
            if (!own)
                loot.items[i].is_looted = true;   // the core leaves free-for-all items unmarked: it would be taken twice
        }
        p->SetLootGUID(oldLoot);
        // Full bags: what is left is rolled now (its planned affixes / name) and mailed by the companion.
        std::vector<Item*> overflow;
        for (uint8 i = 0; i < uint8(loot.items.size()); ++i)
        {
            LootItem& li = loot.items[i];
            QuestItem* own = nullptr;
            if (li.needs_quest || !MayTake(p, corpse, i, own))
                continue;
            ItemPosCountVec dest;
            if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, li.itemid, std::max<uint32>(1, li.count)) != EQUIP_ERR_INV_FULL)
                continue;   // only full bags are mailed: a unique item the player already has stays on the corpse
            Item* it = Item::CreateItem(li.itemid, std::max<uint32>(1, li.count), p);
            if (!it)
                continue;
            if (li.randomPropertyId)
                it->SetItemRandomProperties(li.randomPropertyId);
            std::string why;
            Arpg::Loot::RollPlan plan;
            if (li.randomPropertyId < 0 && Arpg::Loot::TakePlan(li.itemid, li.randomPropertyId, plan))
                Arpg::Loot::ApplyRoll(p, it, plan, why);
            else
                Arpg::Loot::RollForItem(p, it, ItemPickupSourceType::CreatureLoot, why, corpse->GetEntry());
            overflow.push_back(it);
            if (own)
                own->is_looted = true;
            else
                li.is_looted = true;
            if (loot.unlootedCount)
                --loot.unlootedCount;
        }
        for (size_t i = 0; i < overflow.size(); i += MAX_MAIL_ITEMS)
        {
            MailDraft draft("Loot Companion", "Your bags were full, so I sent you these.");
            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
            for (size_t j = i; j < overflow.size() && j < i + MAX_MAIL_ITEMS; ++j)
            {
                overflow[j]->SaveToDB(trans);   // the mail stores only the item's number: unsaved, it is gone after a relog
                draft.AddItem(overflow[j]);
            }
            draft.SendMailTo(trans, MailReceiver(p), MailSender(MAIL_CREATURE, PetEntry), MAIL_CHECK_MASK_COPIED);
            CharacterDatabase.CommitTransaction(trans);
        }
        if (!overflow.empty())
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "lootpet mailed items=" + std::to_string(overflow.size()));
        if (ArpgHooks::NothingLeftToLoot(corpse))
        {
            if (!loot.isLooted())
                loot.clear();   // hidden drops are left: gone, or the corpse would be queued again
            corpse->RemoveFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
            corpse->AllLootRemovedFromCorpse();
        }
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "lootpet looted corpse=" + std::to_string(corpse->GetEntry()) +
            " items=" + std::to_string(items) + " gold=" + std::to_string(gold));
    }

    // Owner 2026-12-01: corpses were skipped when the killing blow was not the player's (a Warlock's demon, a party member):
    // the core reports only the player's own kills. Every 2 s the corpses near the player that they may loot are queued too,
    // so the queue does not depend on who killed what or on the pet's movement.
    void ScanCorpses(Player* p, Arpg::Settings const& s, uint32 now)
    {
        if (s.lootPetScanRadius <= 0.0f)
            return;
        uint32 key = p->GetGUID().GetCounter();
        bool first = false;   // first scan after login / switching it on: what lies around already is only noted as done
        {
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(key);
            if (st.lastScan && getMSTimeDiff(st.lastScan, now) < 2000)
                return;
            first = !st.lastScan;
            st.lastScan = now;
        }
        std::list<Unit*> units;
        Trinity::AnyDeadUnitCheck check;
        Trinity::UnitListSearcher<Trinity::AnyDeadUnitCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, s.lootPetScanRadius);
        units.sort([p](Unit* a, Unit* b) { return p->GetExactDist2dSq(a) < p->GetExactDist2dSq(b); });
        std::lock_guard<std::mutex> l(g_lock);
        PetState& st = State(key);
        for (Unit* u : units)
        {
            Creature* c = u->ToCreature();
            if (!c || c->IsPet() || !p->IsWithinDistInMap(c, s.lootPetScanRadius) || !p->IsAllowedToLoot(c))
                continue;
            uint64 guid = c->GetGUID().GetRawValue();
            if (Queued(st, guid))
                continue;
            if (first)
            {
                st.done.push_back(guid);
                if (st.done.size() > 200)
                    st.done.pop_front();
                continue;
            }
            if (st.queue.size() >= 50)
                continue;
            st.queue.push_back(guid);
            Arpg::TestEvents::Record(key, "lootpet queued corpse=" + std::to_string(c->GetEntry()) + " (scan)");
        }
    }

    void Tick(Player* p)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        uint32 key = p->GetGUID().GetCounter();
        uint32 now = getMSTime();
        uint64 petGuid = 0, target = 0;
        uint32 moveStart = 0, returnStart = 0;
        bool on = false;
        {
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(key);
            if (st.lastTick && getMSTimeDiff(st.lastTick, now) < 500)
                return;
            st.lastTick = now;
            on = st.on && s.lootPetEnabled;
            petGuid = st.pet;
            target = st.target;
            moveStart = st.moveStart;
            returnStart = st.returnStart;
        }
        if (!on)
        {
            if (petGuid)
            {
                Despawn(p, petGuid);
                std::lock_guard<std::mutex> l(g_lock);
                PetState& st = State(key);
                st.pet = 0;
                st.queue.clear();
                st.target = 0;
            }
            return;
        }
        // m47 (owner 2026-12-25): away while the player flies (it stayed on the ground and pulled monsters), back on landing.
        if (s.m9.lootPetHideFlying && Arpg::Character::IsFlyingAway(p))
        {
            if (petGuid)
            {
                Despawn(p, petGuid);
                Arpg::TestEvents::Record(key, "lootpet away (flying)");
            }
            // Corpses left behind are not chased after landing; those near the player are found by the scan again.
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(key);
            st.pet = 0;
            st.queue.clear();
            st.target = 0;
            st.returnStart = 0;
            return;
        }
        if (!p->IsAlive() || p->IsInFlight())
            return;
        // Keep the pet with the player (zoning, teleports, death of the pet).
        Creature* pet = petGuid ? ObjectAccessor::GetCreature(*p, ObjectGuid(petGuid)) : nullptr;
        if (!pet || !pet->IsAlive() || pet->GetMapId() != p->GetMapId() || !pet->IsWithinDistInMap(p, 80.0f))
        {
            if (pet)
                pet->DespawnOrUnsummon();
            pet = Summon(p);
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(key);
            st.pet = pet ? pet->GetGUID().GetRawValue() : 0;
            if (st.target)   // the corpse it was on its way to stays first in line
                st.queue.push_front(st.target);
            st.target = 0;
            if (!pet)
                return;
            target = 0;
        }
        // Same phase as the player (owner 2026-12-06: phased zones like Silverpine - summoned before a quest step changed the
        // player's phase, it stayed in the old one: corpses "out of reach", and it could vanish for the player).
        if (pet->GetPhaseMask() != p->GetPhaseMask() || pet->GetPhases() != p->GetPhases())
        {
            std::set<uint32> const want = p->GetPhases();
            std::set<uint32> const have = pet->GetPhases();
            for (uint32 id : have)
                if (!want.count(id))
                    pet->SetPhased(id, false, false);
            for (uint32 id : want)
                if (!have.count(id))
                    pet->SetPhased(id, false, true);
            pet->SetPhaseMask(p->GetPhaseMask(), true);   // also refreshes who can see it
            Arpg::TestEvents::Record(key, "lootpet phase synced mask=" + std::to_string(p->GetPhaseMask()) + " ids=" +
                std::to_string(want.size()));
        }
        // Companion roles (vendor, repair, bank, mail, reforge, transmog, void): native NPC flags, cleared in combat.
        {
            uint32 want = (p->IsInCombat() && !s.companionInCombat) ? 0u : s.companionNpcFlags;
            if (pet->GetUInt32Value(UNIT_FIELD_NPC_FLAGS) != want)
                pet->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, want);
        }
        // Always running (owner 2026-12-06: "lagging a LOT", slow to corpses - a walking companion ignores the run speed).
        if (pet->IsWalking())
            pet->SetWalk(false);
        // Speed (owner 2026-12-06: "zooming - it catches up, stops, advances again; very choppy"): following the player it
        // runs at the player's own speed (mounted too) like a real pet, so it trails smoothly; on its way to a corpse or back
        // it uses its own fast loot speed (or the player's, when faster).
        {
            float const playerRate = p->GetSpeedRate(MOVE_RUN);
            // A bit faster than the player, but never below normal running speed: m81, a player slowed to a standstill gave the
            // pet a rate of 0.0000006, its path took longer than an int32 of ms and the assert stopped the server.
            float const follow = std::max(1.0f, playerRate * float(s.lootPetFollowSpeedPct) / 100.0f);
            float const want = (target || returnStart) ? std::max(pet->GetCreatureTemplate()->speed_run, playerRate) : follow;
            if (std::fabs(pet->GetSpeedRate(MOVE_RUN) - want) > 0.01f)
                pet->SetSpeed(MOVE_RUN, want);
        }
        // Back beside the player (owner 2026-12-01: it sat on corpses and blocked clicking the quest loot left there for
        // the player): a follow does not move a pet that is already in range, so it walks to its follow spot first.
        // Owner 2026-12-06: with the follow spot at 3 yd a "within 3 yd" check often missed by a hair, so it stood at the spot until
        // the reach timeout - it lingered. Follow distance + 1.5 yd.
        if (returnStart && !target && (pet->IsWithinDist2d(p, FollowDist + 1.5f) || getMSTimeDiff(returnStart, now) > s.lootPetReachTimeoutMs))
        {
            pet->GetMotionMaster()->MoveFollow(p, FollowDist, float(M_PI) * 0.75f);
            std::lock_guard<std::mutex> l(g_lock);
            State(key).returnStart = 0;
            returnStart = 0;
        }
        // Unstick (owner 2026-12-06: "got stuck near a Webbed Victim, came free when I killed something else"): following,
        // standing still well behind the player -> follow again; very far behind -> next to the player.
        if (!target && !returnStart && pet->movespline->Finalized())
        {
            float const d = pet->GetDistance(p);
            if (d > 30.0f)
            {
                Position beside = p->GetNearPosition(FollowDist, float(M_PI) * 0.75f);
                pet->NearTeleportTo(beside.GetPositionX(), beside.GetPositionY(), beside.GetPositionZ(), p->GetOrientation());
                pet->GetMotionMaster()->MoveFollow(p, FollowDist, float(M_PI) * 0.75f);
                Arpg::TestEvents::Record(key, "lootpet unstuck teleport dist=" + std::to_string(int(d)));
            }
            else if (d > FollowDist + 5.0f)
            {
                pet->GetMotionMaster()->MoveFollow(p, FollowDist, float(M_PI) * 0.75f);
                Arpg::TestEvents::Record(key, "lootpet unstuck follow dist=" + std::to_string(int(d)));
            }
        }
        ScanCorpses(p, s, now);
        if (s.lootPetWaitForCombatEnd && p->IsInCombat())
        {
            Arpg::TestEvents::Record(key, "lootpet waits (combat)");
            return;
        }
        // Next corpse.
        if (!target)
        {
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(key);
            while (!st.queue.empty() && !target)
            {
                target = st.queue.front();
                st.queue.pop_front();
                Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(target));
                if (!c || c->IsAlive() || c->loot.isLooted())
                {
                    Arpg::TestEvents::Record(key, std::string("lootpet skip ") + (!c ? "gone" : c->IsAlive() ? "alive" : "empty"));
                    target = 0;
                }
            }
            st.target = target;
            st.moveStart = now;
            moveStart = now;
            if (target)
                if (Creature* c = ObjectAccessor::GetCreature(*p, ObjectGuid(target)))
                {
                    // Loot speed BEFORE the move (owner 2026-12-06: picked while following, it set off at the player's slow
                    // follow pace - the path keeps the speed it starts with - and looked like it ignored the corpse).
                    LootSpeed(p, pet);
                    pet->GetMotionMaster()->MovePoint(1, c->GetPositionX(), c->GetPositionY(), c->GetPositionZ());
                }
        }
        if (!target)
            return;
        Creature* corpse = ObjectAccessor::GetCreature(*p, ObjectGuid(target));
        bool done = !corpse || corpse->IsAlive() || corpse->loot.isLooted();
        // Pet range affix (hundredths of %): the companion reaches corpses from further away.
        float reach = 3.0f * (1.0f + float(Arpg::Loot::EffectTotal(p, Arpg::Core::Effect::PetRangePct)) / 10000.0f);
        // Owner 2026-12-06: it sat on the corpse and only looted after a pause - the path can end just outside the 3 yd reach,
        // so it waited for the reach timeout. Arrived (not moving any more) within reach + 2 yd counts too.
        // Plain distance (owner 2026-12-06, Silverpine): IsWithinDistInMap also compares phases, and in a phased zone the
        // companion stood ON the corpse (dist 0) yet counted as out of reach until the 3 s timeout.
        // 2026-12-12 crash: the corpse can be gone (despawned / removed) - no distance to a null corpse.
        if (!corpse)
            done = true;
        float const dist = corpse ? pet->GetDistance(corpse) : 0.0f;
        bool const arrived = !done && pet->movespline->Finalized() && dist <= reach + 2.0f;
        if (!done && (arrived || dist <= reach || getMSTimeDiff(moveStart, now) > s.lootPetReachTimeoutMs))
        {
            Arpg::TestEvents::Record(key, "lootpet reach ms=" + std::to_string(getMSTimeDiff(moveStart, now)) + " dist=" +
                std::to_string(int(pet->GetDistance(corpse) * 10.0f) / 10.0f).substr(0, 4) + " arrived=" + (arrived ? "1" : "0"));
            Transfer(p, corpse);   // reached it, or unreachable: loot from where it is
            done = true;
            std::lock_guard<std::mutex> l(g_lock);
            ++State(key).looted;
        }
        if (done)
        {
            bool more;
            {
                std::lock_guard<std::mutex> l(g_lock);
                PetState& st = State(key);
                st.done.push_back(st.target);
                if (st.done.size() > 200)
                    st.done.pop_front();
                st.target = 0;
                more = !st.queue.empty();
            }
            if (!more)
            {
                Position spot = p->GetNearPosition(FollowDist, float(M_PI) * 0.75f);
                LootSpeed(p, pet);
                pet->GetMotionMaster()->MovePoint(2, spot);
                std::lock_guard<std::mutex> l(g_lock);
                State(key).returnStart = now;
                Arpg::TestEvents::Record(key, "lootpet returns dist=" + std::to_string(int(pet->GetDistance(p))));
            }
        }
    }

    // Right-click on the companion: its owner gets a menu of the enabled roles; each opens the game's own window.
    enum CompanionAction : uint32 { ACT_VENDOR = 1, ACT_BANK = 2, ACT_MAIL = 3, ACT_LOOKS = 4, ACT_SALVAGE = 5, ACT_CATALYSTS = 6,
        ACT_BLANKS = 7, ACT_RIFT = 8, ACT_RIFT_CLOSE = 9, ACT_TRAINER = 10, ACT_RESET_SPEC = 11, ACT_RESET_TALENTS = 12, ACT_DUAL_SPEC = 13,
        ACT_PROVING = 14, ACT_PROF_MENU = 15, ACT_PROF_BASE = 4000, ACT_PROFESSIONS = 16, ACT_IMBUE = 17, ACT_STATIONS = 18, ACT_TOOLS = 19, ACT_STATION_BASE = 8000, ACT_VOWS = 20, ACT_VOW_SLOT_BASE = 21, ACT_BAGS = 26, ACT_BAG_BUY = 27,   /* 22 = Vow slot 2 */ ACT_BAG_UP_BASE = 600000, ACT_VOW_SET_BASE = 9000, ACT_PROF_SKILL_BASE = 5000,
        ACT_PROF_TRAIN_BASE = 6000, ACT_RECIPE_PAGE_BASE = 10000, ACT_SUPPLY_PAGE_BASE = 20000, ACT_WORKBENCH_BASE = 7000, ACT_RIFT_LEVEL_BASE = 400000, ACT_BLANK_SLOT_BASE = 2000, ACT_BLANK_BUY_BASE = 3000,   // buy: base + slot * 10 + quality
        ACT_BUY_BASE = 50, ACT_MODEL_BASE = 100, ACT_MOUNT_PAGE_BASE = 500000, ACT_MOUNT_BUY_BASE = 1000000,
        ACT_ALT = 24, ACT_ALT_TAXI = 25, ACT_ALT_LEVEL_BASE = 700000, ACT_ALT_TAXI_BASE = 100000000, ACT_GLYPHS = 28, ACT_BREAK = 29, ACT_GAUNTLET = 30, ACT_GAUNTLET_NEW = 31, ACT_GAUNTLET_LEAVE = 32, ACT_BREAK_BASE = 60 };   // m67: break base + band * 2 + (1 = ten at once)   // m36: 28   // m27: level + 700000, mate guid + 1e8
    uint32 const MountVendorEntry = 1000002;   // npc_vendor list of the mount shop (never spawned)

    // m27-alt-catchup: "Level up / catch up" page - raise to a step up to the account's highest level, copy flight paths.
    void ShowAltMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        if (sArpgConfig.Get().m9.altCatchUp)
        {
            int const top = Arpg::Character::AccountMaxLevel(player);
            std::vector<int> const options = Arpg::Character::AltLevelOptions(player, top);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, options.empty() ?
                "(No other character on your account is above level " + std::to_string(player->GetLevel()) + ")" :
                "(Highest level on your account: " + std::to_string(top) + ")", GOSSIP_SENDER_MAIN, ACT_ALT);
            for (int level : options)
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Raise to level " + std::to_string(level), GOSSIP_SENDER_MAIN,
                    ACT_ALT_LEVEL_BASE + uint32(level), "Raise " + player->GetName() + " to level " + std::to_string(level) +
                    "? Levels can't be lowered again.", 0, false);
        }
        if (sArpgConfig.Get().m9.altCatchUpTaxi)
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "Copy flight paths from another character", GOSSIP_SENDER_MAIN, ACT_ALT_TAXI);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
    }

    void ShowAltTaxiMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        std::vector<Arpg::Character::AccountMate> const mates = Arpg::Character::AccountMates(player);
        if (mates.empty())
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "(No other character on your account)", GOSSIP_SENDER_MAIN, ACT_ALT_TAXI);
        for (size_t i = 0; i < mates.size() && i < 25; ++i)
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, mates[i].Label(), GOSSIP_SENDER_MAIN, ACT_ALT_TAXI_BASE + mates[i].guid);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", GOSSIP_SENDER_MAIN, ACT_ALT);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
    }

    // m23-bag-upgrades: "Bags" page - upgrade each equipped pouch / Essence Bag, buy an Essence Bag.
    void ShowBagsMenu(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        uint32 const have = player->GetItemCount(Arpg::Charms::EssenceEntry);
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
        {
            Bag* bag = player->GetBagByPos(slot);
            Arpg::Charms::BagTier const* cur = bag ? Arpg::Charms::GetBagTier(bag->GetEntry()) : nullptr;
            if (!cur)
                continue;
            ItemTemplate const* proto = bag->GetTemplate();
            std::string const name = proto ? proto->Name1 : "bag";
            Arpg::Charms::BagTier const* next = Arpg::Charms::NextBagTier(*cur);
            if (!next)
            {
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, name + ": fully upgraded (" + std::to_string(cur->slots) + " slots)",
                    GOSSIP_SENDER_MAIN, ACT_BAGS);
                continue;
            }
            std::string what = std::to_string(cur->slots) + " -> " + std::to_string(next->slots) + " slots";
            if (cur->pouch)
                what += ", charm slots " + std::to_string(cur->charmSlots) + " -> " + std::to_string(next->charmSlots);
            AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "Upgrade " + name + " (" + what + ") - " + std::to_string(next->cost) +
                " essences", GOSSIP_SENDER_MAIN, ACT_BAG_UP_BASE + slot,
                "Upgrade your " + name + " for " + std::to_string(next->cost) + " Salvaged Essence? Its contents stay inside.", 0, false);
        }
        if (Arpg::Charms::BagTier const* first = Arpg::Charms::FirstBagTier(false))
            AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Buy an Essence Bag (" + std::to_string(first->slots) + " slots) - " +
                std::to_string(first->cost) + " essences", GOSSIP_SENDER_MAIN, ACT_BAG_BUY);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "(You have " + std::to_string(have) + " Salvaged Essence)", GOSSIP_SENDER_MAIN, ACT_BAGS);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
    }


    class ArpgCompanionCreatureScript : public CreatureScript
    {
    public:
        ArpgCompanionCreatureScript() : CreatureScript("arpg_companion") { }

        bool OnGossipHello(Player* player, Creature* creature) override
        {
            ClearGossipMenuFor(player);
            if (creature->GetOwnerGUID() != player->GetGUID() && creature->ToTempSummon() &&
                creature->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
            {
                CloseGossipMenuFor(player);
                return true;   // someone else's companion
            }
            uint32 f = creature->GetUInt32Value(UNIT_FIELD_NPC_FLAGS);
            if (f & UNIT_NPC_FLAG_VENDOR)
                AddGossipItemFor(player, GOSSIP_ICON_VENDOR, (f & UNIT_NPC_FLAG_REPAIR) ? "Sell and repair" : "Sell", GOSSIP_SENDER_MAIN, ACT_VENDOR);
            if (f & UNIT_NPC_FLAG_BANKER)
                AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "Bank", GOSSIP_SENDER_MAIN, ACT_BANK);
            if (f & UNIT_NPC_FLAG_MAILBOX)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Mailbox", GOSSIP_SENDER_MAIN, ACT_MAIL);
            Arpg::Loot::SalvagePreview sp = Arpg::Loot::PreviewSalvage(player);
            if (sp.items > 0)
                AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "Salvage " + std::to_string(sp.items) + " affixed item(s) for " +
                    std::to_string(sp.essences) + " essence(s)", GOSSIP_SENDER_MAIN, ACT_SALVAGE,
                    "Salvage " + std::to_string(sp.items) + " affixed green/blue item(s) from your bags? Equipped gear, the bank and "
                    "Uniques are kept.", 0, false);
            AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Buy catalysts (" + std::to_string(player->GetItemCount(700010)) +
                " essences)", GOSSIP_SENDER_MAIN, ACT_CATALYSTS);
            for (int band = 2; band <= 3; ++band)   // m67: only while there is something to break down
                if (Arpg::Loot::CatalystBreakYield(band) > 0 && player->HasItemCount(Arpg::Loot::CatalystItemForBand(band), 1))
                {
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Break down catalysts", GOSSIP_SENDER_MAIN, ACT_BREAK);
                    break;
                }
            if (sArpgConfig.Get().blankEnabled)
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Blank bases for essences", GOSSIP_SENDER_MAIN, ACT_BLANKS);
            AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Bags (Charm Pouch and Essence Bag upgrades)", GOSSIP_SENDER_MAIN, ACT_BAGS);
            if (sArpgConfig.Get().mountShopEnabled)
                AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Mounts for gold", GOSSIP_SENDER_MAIN, ACT_MOUNT_PAGE_BASE);
            if (sArpgConfig.Get().glyphShopEnabled)   // m36-glyph-shop
                AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Glyphs", GOSSIP_SENDER_MAIN, ACT_GLYPHS);
            if (sArpgConfig.Get().m9.gauntletEnabled)   // m83
            {
                int total = 0;
                int const beaten = Arpg::Dungeons::UnfinishedGauntlet(player, total);
                if (Arpg::Dungeons::IsGauntlet(player->GetMap()))
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Leave the Gauntlet (back to where you were)", GOSSIP_SENDER_MAIN, ACT_GAUNTLET_LEAVE);
                else if (beaten >= 0)
                {
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Return to the Gauntlet (" + std::to_string(beaten) + " of " +
                        std::to_string(total) + " beaten)", GOSSIP_SENDER_MAIN, ACT_GAUNTLET);
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Start a new Gauntlet", GOSSIP_SENDER_MAIN, ACT_GAUNTLET_NEW);
                }
                else
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Enter the Gauntlet (" + std::to_string(total) + " Superuniques in a row)",
                        GOSSIP_SENDER_MAIN, ACT_GAUNTLET);
            }
            if (sArpgConfig.Get().m9.riftEnabled)
                AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Open a Rift (your key: " + std::to_string(Arpg::Dungeons::KeyLevel(player)) + ")",
                    GOSSIP_SENDER_MAIN, ACT_RIFT);
            if (sArpgConfig.Get().m9.companionTrainer)
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Class trainer", GOSSIP_SENDER_MAIN, ACT_TRAINER);
            if (sArpgConfig.Get().m9.companionProfessions)
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Professions", GOSSIP_SENDER_MAIN, ACT_PROFESSIONS);
            if (Arpg::Character::VowSlots(player) > 0)   // m17-vows
                AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Vows (powers with a price)", GOSSIP_SENDER_MAIN, ACT_VOWS);
            if (sArpgConfig.Get().m9.altCatchUp || sArpgConfig.Get().m9.altCatchUpTaxi)   // m27-alt-catchup
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Level up / catch up (levels, flight paths)", GOSSIP_SENDER_MAIN, ACT_ALT);
            AddGossipItemFor(player, GOSSIP_ICON_TABARD, "Change appearance", GOSSIP_SENDER_MAIN, ACT_LOOKS);
            SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
        {
            ClearGossipMenuFor(player);
            // m27-alt-catchup (first: its action ids sit above the mount ranges)
            if (action == ACT_ALT)
            {
                ShowAltMenu(player, creature);
                return true;
            }
            if (action == ACT_ALT_TAXI)
            {
                ShowAltTaxiMenu(player, creature);
                return true;
            }
            if (action >= ACT_ALT_TAXI_BASE)
            {
                CloseGossipMenuFor(player);
                std::string why;
                uint32 const from = action - ACT_ALT_TAXI_BASE;
                std::string fromName = "that character";
                for (Arpg::Character::AccountMate const& m : Arpg::Character::AccountMates(player))
                    if (m.guid == from)
                        fromName = m.name;
                int const added = Arpg::Character::CopyFlightPaths(player, from, why);
                ChatHandler(player->GetSession()).SendSysMessage(added < 0 ? ("Flight paths not copied: " + why).c_str() :
                    ("|cff66ccff[ARPG]|r " + std::to_string(added) + " new flight path" + (added == 1 ? "" : "s") + " from " +
                     fromName + " (" + why + ").").c_str());
                return true;
            }
            if (action > ACT_ALT_LEVEL_BASE && action <= ACT_ALT_LEVEL_BASE + 255)
            {
                CloseGossipMenuFor(player);
                std::string why;
                int const level = int(action - ACT_ALT_LEVEL_BASE);
                ChatHandler(player->GetSession()).SendSysMessage(Arpg::Character::RaiseAlt(player, level, why) ?
                    ("|cff66ccff[ARPG]|r You are now level " + std::to_string(level) + ".").c_str() : ("Not raised: " + why).c_str());
                return true;
            }
            if (action == ACT_BAGS || action == ACT_BAG_BUY || (action >= ACT_BAG_UP_BASE && action < ACT_BAG_UP_BASE + 100))
            {
                std::string why;
                bool ok = true;
                if (action == ACT_BAG_BUY)
                    ok = Arpg::Charms::BuyEssenceBag(player, why);
                else if (action != ACT_BAGS)
                    ok = Arpg::Charms::UpgradeBag(player, player->GetItemByPos(INVENTORY_SLOT_BAG_0, uint8(action - ACT_BAG_UP_BASE)), why);
                if (action != ACT_BAGS)
                    ChatHandler(player->GetSession()).SendSysMessage(ok ? (action == ACT_BAG_BUY ? "Essence Bag bought." : "Bag upgraded. If the new slots do not show, log out and back in once.")
                        : ("Not done: " + why).c_str());
                ShowBagsMenu(player, creature);
                return true;
            }
            if (action >= ACT_MOUNT_BUY_BASE)
            {
                CloseGossipMenuFor(player);
                std::string out;
                Arpg::Loot::BuyMount(player, action - ACT_MOUNT_BUY_BASE, out);
                ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action == ACT_GLYPHS)
            {
                // m36-glyph-shop (owner 2026-12-16): the class's Inscription glyphs at their normal price, a hidden vendor
                // per class (Arpg.GlyphShop.VendorBase + class, sql/tools/gen_glyph_shop.py).
                CloseGossipMenuFor(player);
                uint32 const vendor = sArpgConfig.Get().glyphShopVendorBase + player->GetClass();
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "glyph shop class=" + std::to_string(player->GetClass()) +
                    " vendor=" + std::to_string(vendor));
                player->GetSession()->SendListInventory(creature->GetGUID(), vendor);
                return true;
            }
            if (action >= ACT_MOUNT_PAGE_BASE)
            {
                // A vendor window (owner 2026-11-27): the "Mount Merchant" list (entry 1000002, mount copies without the
                // reputation requirement, sql 2026_11_27_01) shown on the companion; buying works like any vendor.
                CloseGossipMenuFor(player);
                player->GetSession()->SendListInventory(creature->GetGUID(), MountVendorEntry);
                return true;
            }
            // Class trainer (m9-stacks-trainer): what a MoP class trainer offers (spells come by themselves on level-up):
            // reset specialization / talents (the game's own confirm box and price), Dual Specialization, Proving Grounds.
            if (action == ACT_TRAINER)
            {
                if (player->GetLevel() >= 10)
                {
                    bool const free = sArpgConfig.Get().m9.freeRespec;
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, free ? "Reset my class specialization (free)" : "Reset my class specialization",
                        GOSSIP_SENDER_MAIN, ACT_RESET_SPEC, free ? "Reset your specialization? Pick a new one in the talent window." : "", 0, false);
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, free ? "Reset my talents (free)" : "Reset my talents",
                        GOSSIP_SENDER_MAIN, ACT_RESET_TALENTS, free ? "Reset all your talents?" : "", 0, false);
                }
                uint32 const cost = sArpgConfig.Get().m9.dualSpecCost;
                if (player->GetSpecsCount() == 1 && player->GetLevel() >= sWorld->getIntConfig(CONFIG_MIN_DUALSPEC_LEVEL))
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Learn Dual Specialization", GOSSIP_SENDER_MAIN, ACT_DUAL_SPEC,
                        "Learn Dual Specialization?", cost, false);
                if (!Arpg::Character::LearnableProfessions(player).empty())
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Learn a new profession", GOSSIP_SENDER_MAIN, ACT_PROF_MENU);
                if (player->GetLevel() >= 90)
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Enter the Proving Grounds", GOSSIP_SENDER_MAIN, ACT_PROVING);
                if (player->GetLevel() < 10)
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "(Talent resets come at level 10)", GOSSIP_SENDER_MAIN, ACT_TRAINER);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            // Professions (m10-companion-professions): profession -> its trainer window + recipe pages for gold.
            if (action == ACT_PROFESSIONS)
            {
                // m11e-workstations (owner 2026-12-03: "freely craft on the fly, no towns"): forge, anvil, fire... and tools.
                if (sArpgConfig.Get().m9.stationsEnabled && !Arpg::Loot::StationsFor(player).empty())
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "Workstations (forge, anvil, cooking fire...)", GOSSIP_SENDER_MAIN, ACT_STATIONS);
                if (sArpgConfig.Get().m9.stationTools)
                {
                    size_t const missing = Arpg::Loot::MissingTools(player).size();
                    if (missing)
                        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Profession tools (" + std::to_string(missing) + " missing)",
                            GOSSIP_SENDER_MAIN, ACT_TOOLS);
                }
                for (uint32 skill : Arpg::Character::ShopSkills(player))
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, Arpg::Character::SkillName(skill) + (player->HasSkill(skill) ?
                        " (" + std::to_string(player->GetPureSkillValue(skill)) + "/" + std::to_string(player->GetPureMaxSkillValue(skill)) + ")" :
                        std::string(" (not learned)")), GOSSIP_SENDER_MAIN, ACT_PROF_SKILL_BASE + skill);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            // m17-vows: the sworn Vows; pick a slot, then a Vow (any class, any Vow; 0 = give it up).
            if (action == ACT_VOWS)
            {
                // m17b: ArpgUI opens the Vow window on this hidden line (and closes this page); without the add-on the
                // gossip pages below still work.
                ChatHandler(player->GetSession()).SendSysMessage("ARPGO|open");
                int const slots = Arpg::Character::VowSlots(player);
                std::vector<std::string> const lines = Arpg::Character::VowSummary(player);
                for (int i = 0; i < slots && i < 2; ++i)
                    AddGossipItemFor(player, GOSSIP_ICON_BATTLE, (size_t(i) < lines.size() ? lines[size_t(i)] : "Vow") + "  [change]",
                        GOSSIP_SENDER_MAIN, ACT_VOW_SLOT_BASE + uint32(i));
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action == ACT_VOW_SLOT_BASE || action == ACT_VOW_SLOT_BASE + 1)
            {
                uint32 const slot = action - ACT_VOW_SLOT_BASE;
                uint32 const cur = Arpg::Character::SwornVow(player, int(slot));
                std::string why;
                for (auto const& v : Arpg::Character::AllVows())
                    if (v.id != cur && v.id < 100 && Arpg::Character::VowAllowedFor(player, v, why))
                        AddGossipItemFor(player, GOSSIP_ICON_BATTLE, v.name + ": " + v.boon + " | price: " + v.price, GOSSIP_SENDER_MAIN,
                            ACT_VOW_SET_BASE + slot * 100 + v.id, "Swear " + v.name + "?", 0, false);
                if (cur)
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Give up this Vow", GOSSIP_SENDER_MAIN, ACT_VOW_SET_BASE + slot * 100);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", GOSSIP_SENDER_MAIN, ACT_VOWS);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action >= ACT_VOW_SET_BASE && action < ACT_VOW_SET_BASE + 200)
            {
                CloseGossipMenuFor(player);
                uint32 const code = action - ACT_VOW_SET_BASE;
                std::string out;
                bool const ok = Arpg::Character::SetVow(player, int(code / 100), code % 100, false, out);
                if (ok)
                    for (std::string const& line : Arpg::Character::VowSummary(player))
                        ChatHandler(player->GetSession()).PSendSysMessage("|cffffd200%s|r", line.c_str());
                else
                    ChatHandler(player->GetSession()).PSendSysMessage("|cffff4040%s|r", out.c_str());
                return true;
            }
            if (action == ACT_STATIONS)
            {
                auto const stations = Arpg::Loot::StationsFor(player);
                if (stations.size() > 1)
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, "Set up all of mine", GOSSIP_SENDER_MAIN, ACT_STATION_BASE);
                for (auto const& st : stations)
                    AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, st.second, GOSSIP_SENDER_MAIN, ACT_STATION_BASE + st.first);
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", GOSSIP_SENDER_MAIN, ACT_PROFESSIONS);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action >= ACT_STATION_BASE && action < ACT_STATION_BASE + 1000)
            {
                CloseGossipMenuFor(player);
                std::string out;
                bool const ok = Arpg::Loot::SpawnStation(player, action - ACT_STATION_BASE, out);
                ChatHandler(player->GetSession()).PSendSysMessage(ok ? "|cffffd200Set up: %s. It packs up after %u min without use.|r" : "%s",
                    ok ? out.substr(out.find(' ') + 1).c_str() : out.c_str(), sArpgConfig.Get().m9.stationIdleS / 60);
                return true;
            }
            if (action == ACT_TOOLS)
            {
                CloseGossipMenuFor(player);
                std::string out;
                int const n = Arpg::Loot::GiveTools(player, out);
                ChatHandler(player->GetSession()).PSendSysMessage("|cffffd200%d profession tool(s) handed over.|r", n);
                return true;
            }
            if (action > ACT_PROF_SKILL_BASE && action < ACT_PROF_SKILL_BASE + 1000)
            {
                uint32 const skill = action - ACT_PROF_SKILL_BASE;
                std::string const name = Arpg::Character::SkillName(skill);
                // A primary profession not known (or a bare skill without its spell): learn it here; the client's own trainer
                // refuses a third one (two profession slots). Secondary ones are learned in the trainer window.
                for (auto const& pr : Arpg::Character::LearnableProfessions(player))
                    if (pr.second == skill)
                        AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Learn Apprentice " + name, GOSSIP_SENDER_MAIN, ACT_PROF_BASE + skill);
                AddGossipItemFor(player, GOSSIP_ICON_TRAINER, name + " trainer (all ranks and recipes)", GOSSIP_SENDER_MAIN,
                    ACT_PROF_TRAIN_BASE + skill);
                if (Arpg::Loot::HasWorkbench(skill))   // m11-crafting: this profession's blank bases at your level
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Workbench (blank bases at your level)", GOSSIP_SENDER_MAIN,
                        ACT_WORKBENCH_BASE + skill);
                if (skill == SKILL_ENCHANTING)   // m11-crafting: reroll / raise / add an affix with catalysts
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Imbue (change an item's affixes)", GOSSIP_SENDER_MAIN, ACT_IMBUE);
                {
                    // Supplies (owner 2026-11-30: "craft on the fly"): the reagents base-game vendors sell.
                    auto pages = Arpg::Character::SupplyPages(skill);
                    for (auto const& pg : pages)
                        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Supplies" + (pages.size() > 1 ?
                            " (page " + std::to_string(pg.first + 1) + "/" + std::to_string(pages.size()) + ")" : std::string()) +
                            " - " + std::to_string(pg.second) + " items", GOSSIP_SENDER_MAIN, ACT_SUPPLY_PAGE_BASE + skill * 10 + pg.first);
                }
                if (sArpgConfig.Get().m9.recipeShop)
                {
                    auto pages = Arpg::Character::RecipePages(skill);
                    for (auto const& pg : pages)
                        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Reputation recipes for gold" + (pages.size() > 1 ?
                            " (page " + std::to_string(pg.first + 1) + "/" + std::to_string(pages.size()) + ")" : std::string()) +
                            " - " + std::to_string(pg.second) + " recipes", GOSSIP_SENDER_MAIN, ACT_RECIPE_PAGE_BASE + skill * 10 + pg.first);
                }
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", GOSSIP_SENDER_MAIN, ACT_PROFESSIONS);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action > ACT_PROF_TRAIN_BASE && action < ACT_PROF_TRAIN_BASE + 1000)
            {
                // The trainer list goes out while the menu is still open, as a real trainer's (owner 2026-11-30: closing it
                // first made the client drop the list - no window, no error; an Undercity trainer worked).
                std::string out;
                if (!Arpg::Character::OpenProfessionTrainer(player, creature, action - ACT_PROF_TRAIN_BASE, out))
                {
                    CloseGossipMenuFor(player);
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                }
                return true;
            }
            if (action == ACT_IMBUE)
            {
                CloseGossipMenuFor(player);
                ChatHandler(player->GetSession()).SendSysMessage("ARPGI|open");
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "imbue open");
                return true;
            }
            if (action > ACT_WORKBENCH_BASE && action < ACT_WORKBENCH_BASE + 1000)
            {
                CloseGossipMenuFor(player);
                ChatHandler(player->GetSession()).PSendSysMessage("ARPGW|open|%u", action - ACT_WORKBENCH_BASE);
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "workbench open skill=" + std::to_string(action - ACT_WORKBENCH_BASE));
                return true;
            }
            if (action >= ACT_SUPPLY_PAGE_BASE && action < ACT_SUPPLY_PAGE_BASE + 10000)
            {
                CloseGossipMenuFor(player);
                uint32 const code = action - ACT_SUPPLY_PAGE_BASE;
                std::string out;
                if (!Arpg::Character::OpenSupplyPage(player, creature, code / 10, code % 10, out))
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action >= ACT_RECIPE_PAGE_BASE && action < ACT_RECIPE_PAGE_BASE + 10000)
            {
                CloseGossipMenuFor(player);
                uint32 const code = action - ACT_RECIPE_PAGE_BASE;
                std::string out;
                if (!Arpg::Character::OpenRecipePage(player, creature, code / 10, code % 10, out))
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action == ACT_PROF_MENU)
            {
                for (auto const& pr : Arpg::Character::LearnableProfessions(player))
                {
                    std::string label = pr.first;
                    label[0] = char(std::toupper((unsigned char)label[0]));
                    AddGossipItemFor(player, GOSSIP_ICON_TRAINER, "Apprentice " + label, GOSSIP_SENDER_MAIN, ACT_PROF_BASE + pr.second);
                }
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action > ACT_PROF_BASE && action < ACT_PROF_BASE + 1000)
            {
                CloseGossipMenuFor(player);
                std::string out;
                Arpg::Character::LearnProfession(player, action - ACT_PROF_BASE, out);
                ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action == ACT_RESET_SPEC || action == ACT_RESET_TALENTS)
            {
                CloseGossipMenuFor(player);
                if (player->GetLevel() < 10)
                    return true;
                if (sArpgConfig.Get().m9.freeRespec)
                {
                    // Owner 2026-11-28: "No cost. I want full freedom to play around with builds." The core's no-cost reset.
                    bool const spec = action == ACT_RESET_SPEC;
                    player->ResetTalents(true, !spec, spec);
                    player->SendTalentsInfoData();
                    ChatHandler(player->GetSession()).SendSysMessage(spec ? "Specialization reset: pick a new one in the talent window (N)."
                        : "Talents reset: pick new ones in the talent window (N).");
                }
                else
                    player->SendTalentWipeConfirm(creature->GetGUID(), action == ACT_RESET_SPEC);
                return true;
            }
            if (action == ACT_DUAL_SPEC)
            {
                CloseGossipMenuFor(player);
                uint32 const cost = sArpgConfig.Get().m9.dualSpecCost;
                if (player->GetSpecsCount() != 1 || player->GetLevel() < sWorld->getIntConfig(CONFIG_MIN_DUALSPEC_LEVEL))
                    return true;
                if (!player->HasEnoughMoney(uint64(cost)))
                {
                    player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, creature, 0, 0);
                    return true;
                }
                player->ModifyMoney(-int64(cost));
                player->CastSpell(player, 63680, true, nullptr, nullptr, player->GetGUID());   // as the stock trainer option
                player->CastSpell(player, 63624, true, nullptr, nullptr, player->GetGUID());
                return true;
            }
            if (action == ACT_PROVING)
            {
                CloseGossipMenuFor(player);
                if (player->GetGroup() || player->IsUsingLfg() || player->GetLevel() < 90)
                    return true;
                lfg::LfgDungeonSet scenario = { 658 };
                sLFGMgr->JoinLfg(player, lfg::PLAYER_ROLE_DAMAGE, scenario, "");
                return true;
            }
            if (action == ACT_GAUNTLET || action == ACT_GAUNTLET_NEW || action == ACT_GAUNTLET_LEAVE)   // m83
            {
                CloseGossipMenuFor(player);
                std::string out;
                if (!(action == ACT_GAUNTLET_LEAVE ? Arpg::Dungeons::LeaveGauntlet(player, out) :
                    Arpg::Dungeons::EnterGauntlet(player, action == ACT_GAUNTLET_NEW, out)))
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            // Rifts (m9-rifts): pick a level up to the key; the next 5-man dungeon entered becomes the rift.
            if (action == ACT_RIFT)
            {
                std::string levels = Arpg::Dungeons::OfferedLevels(player), cur;
                for (char ch : levels + ",")
                    if (ch >= '0' && ch <= '9')
                        cur += ch;
                    else if (!cur.empty())
                    {
                        AddGossipItemFor(player, GOSSIP_ICON_BATTLE, "Rift level " + cur, GOSSIP_SENDER_MAIN,
                            ACT_RIFT_LEVEL_BASE + uint32(std::stoul(cur)));
                        cur.clear();
                    }
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close my open rift", GOSSIP_SENDER_MAIN, ACT_RIFT_CLOSE);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action == ACT_RIFT_CLOSE || (action > ACT_RIFT_LEVEL_BASE && action < ACT_MOUNT_PAGE_BASE))
            {
                CloseGossipMenuFor(player);
                std::string out = action == ACT_RIFT_CLOSE ? Arpg::Dungeons::CloseRift(player) : std::string();
                if (action != ACT_RIFT_CLOSE && !Arpg::Dungeons::OpenRift(player, int(action - ACT_RIFT_LEVEL_BASE), out))
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                else if (action == ACT_RIFT_CLOSE)
                    ChatHandler(player->GetSession()).SendSysMessage("The rift closes.");
                return true;
            }
            // Typed blank bases (m6-blank-bases c): slot -> quality -> buy for essences; the blank rolls at once.
            if (action == ACT_BLANKS)
            {
                std::vector<Arpg::Loot::BlankShopSlot> const& slots = Arpg::Loot::BlankShopSlots();
                for (size_t i = 0; i < slots.size(); ++i)
                    AddGossipItemFor(player, GOSSIP_ICON_VENDOR, slots[i].name, GOSSIP_SENDER_MAIN, ACT_BLANK_SLOT_BASE + uint32(i));
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action >= ACT_BLANK_SLOT_BASE && action < ACT_BLANK_BUY_BASE)
            {
                uint32 slot = action - ACT_BLANK_SLOT_BASE;
                static char const* const names[] = { "", "", "Green", "Blue", "Epic" };
                for (uint32 q = ITEM_QUALITY_UNCOMMON; q <= ITEM_QUALITY_EPIC; ++q)
                    AddGossipItemFor(player, GOSSIP_ICON_VENDOR, std::string(names[q]) + " - " + std::to_string(Arpg::Loot::BlankEssenceCost(q)) +
                        " essences (you have " + std::to_string(player->GetItemCount(700010)) + ")", GOSSIP_SENDER_MAIN,
                        ACT_BLANK_BUY_BASE + slot * 10 + q);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action >= ACT_BLANK_BUY_BASE && action < ACT_BLANK_BUY_BASE + 1000)
            {
                CloseGossipMenuFor(player);
                std::string out;
                uint32 code = action - ACT_BLANK_BUY_BASE;
                Arpg::Loot::BuyBlank(player, int(code / 10), code % 10, out);
                ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action == ACT_CATALYSTS)
            {
                static char const* const names[] = { "", "Lesser Catalyst (tiers 1-2)", "Greater Catalyst (tiers 3-4)",
                    "Grand Catalyst (tier 5+)" };
                for (int band = 1; band <= 3; ++band)
                    AddGossipItemFor(player, GOSSIP_ICON_VENDOR, std::string(names[band]) + " - " +
                        std::to_string(Arpg::Loot::CatalystEssenceCost(band)) + " essences", GOSSIP_SENDER_MAIN, ACT_BUY_BASE + band);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            if (action == ACT_BREAK || (action >= ACT_BREAK_BASE + 4 && action <= ACT_BREAK_BASE + 7))   // m67
            {
                if (action != ACT_BREAK)
                {
                    std::string out;
                    uint32 const code = action - ACT_BREAK_BASE;
                    Arpg::Loot::BreakCatalyst(player, int(code / 2), code % 2 ? 10 : 1, out);
                    ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                }
                // The page stays open, so a big pile goes quickly.
                static char const* const names[] = { "", "Lesser", "Greater", "Grand" };
                bool any = false;
                for (int band = 2; band <= 3; ++band)
                {
                    int const yield = Arpg::Loot::CatalystBreakYield(band);
                    uint32 const have = player->GetItemCount(Arpg::Loot::CatalystItemForBand(band));
                    for (int ten = 0; ten <= 1; ++ten)
                    {
                        int const count = ten ? 10 : 1;
                        if (yield <= 0 || have < uint32(count))
                            continue;
                        any = true;
                        AddGossipItemFor(player, GOSSIP_ICON_INTERACT_1, std::to_string(count) + " " + names[band] + " into " +
                            std::to_string(count * yield) + " " + names[band - 1] + " (you have " + std::to_string(have) + " " +
                            names[band] + ")", GOSSIP_SENDER_MAIN, ACT_BREAK_BASE + band * 2 + ten);
                    }
                }
                if (any)
                    SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                else
                    CloseGossipMenuFor(player);
                return true;
            }
            if (action == ACT_LOOKS)
            {
                std::vector<std::pair<uint32, std::string>> list;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    for (auto const& m : g_models)
                        list.push_back({ m.first, m.second.second });
                }
                for (auto const& m : list)
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, m.second, GOSSIP_SENDER_MAIN, ACT_MODEL_BASE + m.first);
                SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
                return true;
            }
            CloseGossipMenuFor(player);
            if (action == ACT_SALVAGE || (action > ACT_BUY_BASE && action <= ACT_BUY_BASE + 3))
            {
                std::string out;
                if (action == ACT_SALVAGE)
                    Arpg::Loot::DoSalvage(player, out);
                else
                    Arpg::Loot::BuyCatalyst(player, int(action - ACT_BUY_BASE), out);
                ChatHandler(player->GetSession()).SendSysMessage(out.c_str());
                return true;
            }
            if (action > ACT_MODEL_BASE)
            {
                std::string out;
                Arpg::Loot::SetCompanionModel(player, action - ACT_MODEL_BASE, out);
                return true;
            }
            uint32 f = creature->GetUInt32Value(UNIT_FIELD_NPC_FLAGS);
            switch (action)
            {
                case ACT_VENDOR: if (f & UNIT_NPC_FLAG_VENDOR)  player->GetSession()->SendListInventory(creature->GetGUID()); break;
                case ACT_BANK:   if (f & UNIT_NPC_FLAG_BANKER)  player->GetSession()->SendShowBank(creature->GetGUID()); break;
                case ACT_MAIL:   if (f & UNIT_NPC_FLAG_MAILBOX) player->GetSession()->SendShowMailBox(creature->GetGUID()); break;
                default: break;
            }
            return true;
        }
    };

    class ArpgLootPetPlayerScript : public PlayerScript
    {
    public:
        ArpgLootPetPlayerScript() : PlayerScript("arpg_lootpet") { }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (player->IsInWorld() && Arpg::Scaling::IsRealPlayer(player))
                Tick(player);
        }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!killer || !killed || !Arpg::Scaling::IsRealPlayer(killer))
                return;
            std::lock_guard<std::mutex> l(g_lock);
            PetState& st = State(killer->GetGUID().GetCounter());
            // A kill is always a fresh corpse, but a creature keeps its GUID across respawns: one looted before its respawn
            // was still in "done" and the new corpse was skipped silently (owner 2026-12-02: "my pet is skipping some corpses").
            uint64 const fresh = killed->GetGUID().GetRawValue();
            if (std::find(st.done.begin(), st.done.end(), fresh) != st.done.end())
            {
                st.done.erase(std::remove(st.done.begin(), st.done.end(), fresh), st.done.end());
                Arpg::TestEvents::Record(killer->GetGUID().GetCounter(), "lootpet respawned corpse=" + std::to_string(killed->GetEntry()));
            }
            if (st.on && st.queue.size() < 50 && !Queued(st, killed->GetGUID().GetRawValue()))
            {
                st.queue.push_back(killed->GetGUID().GetRawValue());
                Arpg::TestEvents::Record(killer->GetGUID().GetCounter(), "lootpet queued corpse=" + std::to_string(killed->GetEntry()) +
                    " gold=" + std::to_string(killed->loot.gold) + " items=" + std::to_string(killed->loot.items.size()));
            }
        }

        void OnLogout(Player* player) override
        {
            uint64 pet = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_state.find(player->GetGUID().GetCounter());
                if (it != g_state.end())
                {
                    pet = it->second.pet;
                    g_state.erase(it);
                }
            }
            Despawn(player, pet);
        }
    };
}

namespace Arpg::Loot
{
    std::string LoadCompanionModels()
    {
        std::vector<std::pair<uint32, std::pair<uint32, std::string>>> models;
        if (QueryResult r = WorldDatabase.Query("SELECT id, display_id, name FROM arpg_companion_model ORDER BY id"))
            do
            {
                Field* f = r->Fetch();
                models.push_back({ f[0].GetUInt8(), { f[1].GetUInt32(), f[2].GetString() } });
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_models = models;
        return std::to_string(models.size()) + " companion looks";
    }

    bool SetCompanionModel(Player* player, uint32 modelId, std::string& out)
    {
        uint32 guid = player->GetGUID().GetCounter();
        uint32 display = 0;
        uint64 pet = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            display = DisplayOf(modelId);
            if (!display)
            {
                out = "unknown look " + std::to_string(modelId);
                return false;
            }
            g_chosenModel[guid] = modelId;
            pet = State(guid).pet;
        }
        CharacterDatabase.PExecute("REPLACE INTO character_arpg_companion (guid, model_id) VALUES (%u, %u)", guid, modelId);
        if (Creature* c = pet ? ObjectAccessor::GetCreature(*player, ObjectGuid(pet)) : nullptr)
        {
            c->SetDisplayId(display);
            c->SetNativeDisplayId(display);
        }
        out = "model=" + std::to_string(modelId) + " display=" + std::to_string(display);
        return true;
    }

    void InstallLootPet()
    {
        new ArpgLootPetPlayerScript();
        new ArpgCompanionCreatureScript();
    }

    void SetLootPet(Player* player, bool on)
    {
        uint32 key = player->GetGUID().GetCounter();
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (on && !State(key).on)
                State(key).lastScan = 0;   // corpses already lying around are not its business
            State(key).on = on;
            State(key).lastTick = 0;   // act on the next update
        }
        CharacterDatabase.PExecute("REPLACE INTO character_arpg_lootpet (guid, enabled) VALUES (%u, %u)", key, on ? 1u : 0u);
    }

    bool LootPetOn(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return State(player->GetGUID().GetCounter()).on;
    }

    Creature* CompanionOf(Player* player)
    {
        uint64 pet = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_state.find(player->GetGUID().GetCounter());
            if (it != g_state.end())
                pet = it->second.pet;
        }
        return pet ? ObjectAccessor::GetCreature(*player, ObjectGuid(pet)) : nullptr;
    }

    std::string DescribeLootPet(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        PetState& st = State(player->GetGUID().GetCounter());
        char flags[16];
        uint32 f = 0;
        if (Creature* c = st.pet ? ObjectAccessor::GetCreature(*player, ObjectGuid(st.pet)) : nullptr)
            f = c->GetUInt32Value(UNIT_FIELD_NPC_FLAGS);
        std::snprintf(flags, sizeof(flags), "0x%X", f);
        uint32 display = 0;
        int dist = -1;   // pet to player, yards
        std::string extra;
        if (Creature* c = st.pet ? ObjectAccessor::GetCreature(*player, ObjectGuid(st.pet)) : nullptr)
        {
            display = c->GetDisplayId();
            dist = int(c->GetDistance(player) + 0.5f);
            char buf[96];
            std::snprintf(buf, sizeof(buf), " walking=%d run=%.2f player_run=%.2f moving=%d", c->IsWalking() ? 1 : 0,
                c->GetSpeedRate(MOVE_RUN), player->GetSpeedRate(MOVE_RUN), c->movespline->Finalized() ? 0 : 1);
            extra = buf;
        }
        return std::string("lootpet ") + (st.on ? "on" : "off") + " display=" + std::to_string(display) + " model=" +
            std::to_string(ChosenModel(player->GetGUID().GetCounter())) + " pet=" + std::to_string(uint32(ObjectGuid(st.pet).GetCounter())) +
            " queue=" + std::to_string(st.queue.size() + (st.target ? 1 : 0)) + " looted=" + std::to_string(st.looted) + " npcflags=" + flags + " dist=" + std::to_string(dist) + extra;
    }
}
