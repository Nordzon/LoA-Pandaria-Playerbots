// .arpg charm / shrine / goblin / rift (GM, SOAP: explicit character name) and the player's .rift (changes m9-*).
#include "Commands/M9Commands.h"

#include "ArpgConfig.h"
#include "Charms/Charms.h"
#include "Dungeons/Rifts.h"
#include "Dungeons/Gauntlet.h"
#include "Items/Stacks.h"
#include "Items/Binding.h"
#include "Loot/GiveItem.h"
#include "Monsters/TreasureGoblin.h"
#include "World/Shrines.h"
#include "Loot/Stations.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Character/Vows.h"
#include "ArpgHooks.h"

#include "Bag.h"
#include "Creature.h"
#include "GameObject.h"
#include "Item.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"

#include "Spell.h"

#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string>

namespace
{
    using Trinity::ChatCommands::Console;

    std::vector<std::string> Tokens(char const* args)
    {
        std::vector<std::string> out;
        if (!args)
            return out;
        std::istringstream in(args);
        std::string t;
        while (in >> t)
            out.push_back(t);
        return out;
    }

    bool Fail(ChatHandler* handler, std::string const& msg)
    {
        handler->PSendSysMessage("error: %s", msg.c_str());
        handler->SetSentErrorMessage(true);
        return false;
    }

    Player* Online(ChatHandler* handler, std::vector<std::string> const& t, char const* usage)
    {
        if (t.empty() || t[0].size() > 12)
        {
            Fail(handler, usage);
            return nullptr;
        }
        std::string n = t[0];
        for (size_t i = 0; i < n.size(); ++i)
            n[i] = char(i == 0 ? std::toupper(static_cast<unsigned char>(n[i])) : std::tolower(static_cast<unsigned char>(n[i])));
        Player* p = ObjectAccessor::FindPlayerByName(n);
        if (!p || !p->IsInWorld())
        {
            Fail(handler, "character not online");
            return nullptr;
        }
        return p;
    }

    uint32 Num(std::string const& s) { return uint32(std::strtoul(s.c_str(), nullptr, 10)); }

    uint32 g_lastCharm = 0;   // tests: the last charm given (low guid)

    // ---- charms ----
    // .arpg charm give <char> <small|large|grand|heart|coin|sigil|entry>
    bool HandleCharmGive(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg charm give <char> <small|large|grand|heart|coin|sigil|entry>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg charm give <char> <small|large|grand|heart|coin|sigil|entry>");
        std::string const& w = t[1];
        uint32 entry = w == "small" ? Arpg::Charms::SmallCharm : w == "large" ? Arpg::Charms::LargeCharm :
            w == "grand" ? Arpg::Charms::GrandCharm : w == "heart" ? Arpg::Charms::HeartOfThePandaren :
            w == "coin" ? Arpg::Charms::GoblinsLuckyCoin : w == "sigil" ? Arpg::Charms::RiftwalkersSigil :
            w == "random" ? Arpg::Charms::RandomCharmEntry() : Num(w);
        if (!Arpg::Charms::IsCharm(entry))
            return Fail(handler, "not a charm: " + w);
        bool mailed = false;
        Item* it = Arpg::Loot::GiveItem(p, entry, 1, 0, "Charm", mailed);
        if (!it)
            return Fail(handler, "could not create (unique charm already owned?)");
        g_lastCharm = it->GetGUID().GetCounter();
        handler->PSendSysMessage("ok %s charm item=%u guid=%u mailed=%d %s", p->GetName().c_str(), entry, g_lastCharm, mailed ? 1 : 0,
            Arpg::Charms::DescribeItem(g_lastCharm).c_str());
        return true;
    }

    // .arpg charm info <char> [guid|last]
    bool HandleCharmInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg charm info <char> [guid|last]");
        if (!p)
            return false;
        Arpg::Charms::Rescan(p);
        if (t.size() == 2)
        {
            uint32 g = t[1] == "last" ? g_lastCharm : Num(t[1]);
            handler->PSendSysMessage("ok charm guid=%u %s", g, Arpg::Charms::DescribeItem(g).c_str());
            return true;
        }
        handler->PSendSysMessage("ok %s", Arpg::Charms::Describe(p).c_str());
        return true;
    }

    // .arpg charm pouch <char> [equip|remove]   grant check; equip = into a free bag slot; remove = destroy the pouch (tests)
    bool HandleCharmPouch(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg charm pouch <char> [equip|remove]");
        if (!p)
            return false;
        if (t.size() == 2 && t[1] == "equip")
        {
            std::string why;
            if (!Arpg::Charms::EquipPouch(p, why))
                return Fail(handler, why);
            handler->PSendSysMessage("ok pouch %s", why.c_str());
            return true;
        }
        if (t.size() == 2 && t[1] == "remove")
        {
            // Test cleanup: every upgrade-track bag goes (pouch tiers and Essence Bags, m23), with what is inside.
            uint32 n = 0;
            for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)   // bag slots + backpack
                if (Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    if (Arpg::Charms::GetBagTier(it->GetEntry()))
                    {
                        p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                        ++n;
                    }
            for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
                if (Bag* bag = p->GetBagByPos(bagSlot))
                    for (uint32 i = 0; i < bag->GetBagSize(); ++i)
                        if (Item* it = bag->GetItemByPos(uint8(i)))
                            if (Arpg::Charms::GetBagTier(it->GetEntry()))
                            {
                                p->DestroyItem(bagSlot, uint8(i), true);
                                ++n;
                            }
            handler->PSendSysMessage("ok pouch removed=%u", n);
            return true;
        }
        std::string r = Arpg::Charms::EnsurePouch(p);
        handler->PSendSysMessage("ok pouch %s count=%u", r.c_str(), Arpg::Charms::HasPouch(p) ? 1u : 0u);
        return true;
    }

    // .arpg charm move <char> <guid|last> <in|out>
    bool HandleCharmMove(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg charm move <char> <guid|last> <in|out>");
        if (!p)
            return false;
        if (t.size() != 3 || (t[2] != "in" && t[2] != "out"))
            return Fail(handler, "usage: .arpg charm move <char> <guid|last> <in|out>");
        uint32 g = t[1] == "last" ? g_lastCharm : Num(t[1]);
        std::string why;
        if (!Arpg::Charms::MoveCharm(p, g, t[2] == "in", why))
            return Fail(handler, why);
        handler->PSendSysMessage("ok moved %s | %s", why.c_str(), Arpg::Charms::Describe(p).c_str());
        return true;
    }

    // ---- bag upgrades (m23-bag-upgrades) ----
    // .arpg charm bags <char> info | buy | upgrade <bagslot 19-22> | put <guid|last> <pos> | essences <n>
    //   put: moves an item into the equipped pouch at position pos (0-based; charm slots come first)
    //   essences: sets the character's Salvaged Essence count (tests)
    bool HandleCharmBags(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg charm bags <char> info|buy|upgrade <bagslot>|put <guid|last> <pos>|essences <n>";
        Player* p = Online(handler, t, usage);
        if (!p)
            return false;
        std::string const op = t.size() > 1 ? t[1] : "info";
        std::string why;
        if (op == "info")
        {
            handler->PSendSysMessage("ok %s", Arpg::Charms::DescribeBags(p).c_str());
            return true;
        }
        if (op == "buy")
        {
            if (!Arpg::Charms::BuyEssenceBag(p, why))
                return Fail(handler, why);
            handler->PSendSysMessage("ok %s | %s", why.c_str(), Arpg::Charms::DescribeBags(p).c_str());
            return true;
        }
        if (op == "upgrade" && t.size() == 3)
        {
            // <bagslot 19-22>, or "pouch" / "essence": the first such bag in the bag slots, the backpack or a bag
            Item* bag = nullptr;
            if (t[2] == "pouch" || t[2] == "essence")
            {
                auto match = [&](Item* it)
                {
                    Arpg::Charms::BagTier const* bt = it ? Arpg::Charms::GetBagTier(it->GetEntry()) : nullptr;
                    return bt && bt->pouch == (t[2] == "pouch");
                };
                for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_ITEM_END && !bag; ++slot)
                    if (Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot); match(it))
                        bag = it;
                for (uint8 bs = INVENTORY_SLOT_BAG_START; bs < INVENTORY_SLOT_BAG_END && !bag; ++bs)
                    if (Bag* b = p->GetBagByPos(bs))
                        for (uint32 i = 0; i < b->GetBagSize() && !bag; ++i)
                            if (Item* it = b->GetItemByPos(uint8(i)); match(it))
                                bag = it;
            }
            else
                bag = p->GetItemByPos(INVENTORY_SLOT_BAG_0, uint8(Num(t[2])));
            if (!Arpg::Charms::UpgradeBag(p, bag, why))
                return Fail(handler, why);
            handler->PSendSysMessage("ok %s | %s", why.c_str(), Arpg::Charms::DescribeBags(p).c_str());
            return true;
        }
        if (op == "put" && t.size() == 4)
        {
            uint32 const g = t[2] == "last" ? g_lastCharm : Num(t[2]);
            Item* item = p->GetItemByGuid(ObjectGuid(HighGuid::Item, g));
            uint8 pouchSlot = NULL_BAG;
            for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
                if (Bag* b = p->GetBagByPos(slot))
                    if (Arpg::Charms::IsPouch(b->GetEntry()))
                        pouchSlot = slot;
            if (!item || pouchSlot == NULL_BAG)
                return Fail(handler, !item ? "no such item" : "no equipped pouch");
            uint8 const pos = uint8(Num(t[3]));
            ItemPosCountVec dest;
            InventoryResult r = p->CanStoreItem(pouchSlot, pos, dest, item, false);
            if (r != EQUIP_ERR_OK || dest.empty())
                return Fail(handler, "can't store there (error " + std::to_string(uint32(r)) + ")");
            p->SwapItem(item->GetPos(), dest.front().pos);
            Arpg::Charms::Rescan(p);
            handler->PSendSysMessage("ok put pos=%u | %s", uint32(pos), Arpg::Charms::Describe(p).c_str());
            return true;
        }
        if (op == "essences" && t.size() == 3)
        {
            uint32 const want = Num(t[2]);
            uint32 const have = p->GetItemCount(Arpg::Charms::EssenceEntry);
            if (have)
                p->DestroyItemCount(Arpg::Charms::EssenceEntry, have, true);
            bool mailed = false;
            if (want && !Arpg::Loot::GiveItem(p, Arpg::Charms::EssenceEntry, want, 0, "Salvaged Essence", mailed, false))
                return Fail(handler, "could not give essences");
            handler->PSendSysMessage("ok essences=%u mailed=%u", p->GetItemCount(Arpg::Charms::EssenceEntry), mailed ? 1u : 0u);
            return true;
        }
        return Fail(handler, usage);
    }

    // ---- workstations (m11e-workstations) ----
    // .arpg station spawn <char> [id]   id 0 / none = every station the character's professions use
    bool HandleStationSpawn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg station spawn <char> [id]");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Loot::SpawnStation(p, t.size() > 1 ? Num(t[1]) : 0, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    // .arpg station info <char>   the character's stations: distance, seconds left
    bool HandleStationInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg station info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeStations(p).c_str());
        return true;
    }

    // .arpg station clear <char>
    bool HandleStationClear(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg station clear <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s cleared=%d", p->GetName().c_str(), Arpg::Loot::ClearStations(p));
        return true;
    }

    // .arpg station focus <char> <spellId>   would the spell find its spell focus around the character (core search)
    bool HandleStationFocus(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg station focus <char> <spellId>");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg station focus <char> <spellId>") : false;
        handler->PSendSysMessage("%s", Arpg::Loot::CheckSpellFocus(p, Num(t[1])).c_str());
        return true;
    }

    // .arpg station tools <char> [give]   missing profession tools (give: hand them out, same as the companion)
    bool HandleStationTools(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg station tools <char> [give]");
        if (!p)
            return false;
        if (t.size() > 1 && t[1] == "give")
        {
            std::string out;
            Arpg::Loot::GiveTools(p, out);
            handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
            return true;
        }
        std::string ids;
        for (uint32 i : Arpg::Loot::MissingTools(p))
            ids += (ids.empty() ? "" : ",") + std::to_string(i);
        handler->PSendSysMessage("missing=%s", ids.empty() ? "none" : ids.c_str());
        return true;
    }

    // ---- Vows (m17-vows) ----
    // .arpg vow set <char> <slot 1|2> <vowId|0> [force]   force = ignore the switch cooldown and combat
    bool HandleVowSet(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg vow set <char> <slot 1|2> <vowId|0> [force]");
        if (!p)
            return false;
        if (t.size() < 3)
            return Fail(handler, "usage: .arpg vow set <char> <slot 1|2> <vowId|0> [force]");
        std::string out;
        if (!Arpg::Character::SetVow(p, int(Num(t[1])) - 1, Num(t[2]), t.size() > 3 && t[3] == "force", out))
        {
            handler->PSendSysMessage("refused %s", out.c_str());
            return true;
        }
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    // .arpg vow info <char>   sworn Vows, effect lines, live carrier aura amounts, max health
    bool HandleVowInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg vow info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Character::DescribeVows(p).c_str());
        return true;
    }

    // .arpg vow data <char>   the Vow window's lines for that character (m17b; the player's own is .vow data)
    bool HandleVowData(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg vow data <char>");
        if (!p)
            return false;
        for (std::string const& line : Arpg::Character::VowWindowData(p))
            handler->PSendSysMessage("%s", line.c_str());
        return true;
    }

    // .arpg vow cast <char> <spellId> [nearest [entry]]   the character casts the spell (triggered: no cost / cooldown) on itself or on
    // the nearest enemy within 30 yd; prints the aura it left (duration in ms) - Tumbler's Roll, Warden's crowd control.
    // .arpg vow check <char> <spellId>: the server's own cast check for a player cast on himself (not triggered, nothing is
    // cast) - 0 = ok, else the SpellCastResult the client would be told (owner 2026-12-12: Summon Mender said "Invalid target").
    bool HandleVowCheck(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg vow check <char> <spellId>");
        if (!p || t.size() != 2)
            return p ? Fail(handler, "usage: .arpg vow check <char> <spellId>") : false;
        SpellInfo const* si = sSpellMgr->GetSpellInfo(Num(t[1]));
        if (!si)
            return Fail(handler, "no such spell");
        Spell* spell = new Spell(p, si, TRIGGERED_NONE);
        SpellCastTargets targets;
        targets.SetUnitTarget(p);
        spell->InitExplicitTargets(targets);
        WorldObject* obj = spell->m_targets.GetObjectTarget();
        uint32 const explicitRes = uint32(si->CheckExplicitTarget(p, obj, nullptr));
        SpellCastResult const r = spell->CheckCast(true);
        delete spell;
        // the same with no target at all (what a client sends for a self-only spell)
        Spell* bare = new Spell(p, si, TRIGGERED_NONE);
        SpellCastTargets none;
        bare->InitExplicitTargets(none);
        SpellCastResult const rBare = bare->CheckCast(true);
        delete bare;
        std::string eff;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (si->Effects[i].Effect)
                eff += " eff" + std::to_string(i) + "=" + std::to_string(si->Effects[i].Effect) + "/" +
                    std::to_string(si->Effects[i].TargetA.GetTarget()) + "/" + std::to_string(si->Effects[i].TargetB.GetTarget());
        handler->PSendSysMessage("ok vowcheck spell=%u result=%u known=%u | bare=%u mask=%u targets=%u positive=%u obj=%s explicit=%u range=%u%s",
            si->Id, uint32(r), p->HasSpell(si->Id) ? 1u : 0u, uint32(rBare), si->GetExplicitTargetMask(), si->Targets,
            si->IsPositive() ? 1u : 0u, obj ? (obj == p ? "self" : "other") : "none", explicitRes,
            si->RangeEntry ? si->RangeEntry->ID : 0u, eff.c_str());
        return true;
    }

    bool HandleVowCast(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg vow cast <char> <spellId> [nearest]");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg vow cast <char> <spellId> [nearest]") : false;
        uint32 const spell = Num(t[1]);
        Unit* target = p;
        if (t.size() > 2 && t[2] == "nearest")
        {
            // nearest <entry>: that creature (tests: the spawned pack - with bots on, invisible world triggers are near too)
            if (t.size() > 3 && t[3] != "strict")
            {
                Creature* c = p->FindNearestCreature(Num(t[3]), 30.0f, true);
                target = c;
            }
            else
                target = p->SelectNearbyTarget(nullptr, 30.0f);
            if (!target)
                return Fail(handler, "no enemy within 30 yd");
        }
        uint32 const hpBefore = target->GetHealth();
        char dist[16];
        snprintf(dist, sizeof(dist), "%.1f", p->GetDistance(target));
        // strict: keep the equipped-item requirement (tests of Gunslinger); otherwise a fully triggered cast
        bool const strict = !t.empty() && t.back() == "strict";
        if (target != p)
            p->SetFacingToObject(target);   // shots need the target in front (an aggroed pack sits on top of the character)
        p->CastSpell(target, spell, strict ? TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_EQUIPPED_ITEM_REQUIREMENT) : TRIGGERED_FULL_MASK);
        std::string out = "cast spell=" + std::to_string(spell) + " target=" + std::to_string(target->GetEntry()) + " dist=" + dist +
            " hp=" + std::to_string(hpBefore) + "->" + std::to_string(target->GetHealth()) + " alive=" + (target->IsAlive() ? "1" : "0");
        if (SpellInfo const* si = sSpellMgr->GetSpellInfo(spell))
            out += " caster_alive=" + std::to_string(p->IsAlive() ? 1 : 0) + " check_target=" + std::to_string(int(si->CheckTarget(p, target, true))) +
                " valid_attack=" + std::to_string(p->IsValidAttackTarget(target) ? 1 : 0) + " los=" + std::to_string(p->IsWithinLOSInMap(target) ? 1 : 0) +
                " state=" + std::to_string(p->GetUInt32Value(UNIT_FIELD_FLAGS)) +
                " fits=" + std::to_string(p->HasItemFitToSpellRequirements(si) ? 1 : 0) + " eqmask=" + std::to_string(si->EquippedItemSubClassMask) +
                " invmask=" + std::to_string(si->EquippedItemInventoryTypeMask) +
                " ranged=" + std::to_string(int(p->GetWeaponDamageRange(RANGED_ATTACK, MINDAMAGE))) + "-" +
                std::to_string(int(p->GetWeaponDamageRange(RANGED_ATTACK, MAXDAMAGE)));
        if (SpellInfo const* si = sSpellMgr->GetSpellInfo(spell))
        {
            float range = 40.0f;   // what a 40 yd spell reaches for this character (Gunslinger with a melee weapon: less)
            if (ArpgHooks::SpellMaxRange)
                ArpgHooks::SpellMaxRange(p, si, range);
            char r[16];
            snprintf(r, sizeof(r), "%.1f", range);
            out += std::string(" gun_range=") + r;
        }
        for (auto const& kv : target->GetOwnedAuras())
            if (kv.second->GetCasterGUID() == p->GetGUID() || target == p)
                out += " aura=" + std::to_string(kv.first) + ":" + std::to_string(kv.second->GetMaxDuration());
        for (uint32 extra : { 107427u, 910120u })
            if (Aura* a = p->GetAura(extra))
                out += " self=" + std::to_string(extra) + ":" + std::to_string(a->GetMaxDuration());
        handler->PSendSysMessage("%s", out.c_str());
        return true;
    }

    // .arpg vow list   every Vow in arpg_vow
    bool HandleVowList(ChatHandler* handler, char const* /*args*/)
    {
        for (auto const& v : Arpg::Character::AllVows())
            handler->PSendSysMessage("%u %s | %s | price: %s", v.id, v.name.c_str(), v.boon.c_str(), v.price.c_str());
        return true;
    }

    // ---- shrines ----
    // .arpg shrine spawn <char> [id]
    bool HandleShrineSpawn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg shrine spawn <char> [id]");
        if (!p)
            return false;
        std::string why;
        if (!Arpg::World::SpawnShrineNear(p, t.size() > 1 ? Num(t[1]) : 0, why))
            return Fail(handler, why);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), why.c_str());
        return true;
    }

    // .arpg shrine use <char>   the nearest shrine within 40 yd (same code as clicking it)
    bool HandleShrineUse(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg shrine use <char>");
        if (!p)
            return false;
        GameObject* go = Arpg::World::NearestShrine(p, 40.0f);
        if (!go)
            return Fail(handler, "no shrine within 40 yd");
        std::string out;
        if (!Arpg::World::UseShrine(p, go, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    // .arpg shrine info <char>
    bool HandleShrineInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg shrine info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::World::Describe(p).c_str());
        return true;
    }

    // .arpg shrine clear <char>
    bool HandleShrineClear(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg shrine clear <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok shrine buffs removed=%d", Arpg::World::ClearBuffs(p));
        return true;
    }

    // ---- goblins ----
    bool HandleGoblinSpawn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg goblin spawn <char>");
        if (!p)
            return false;
        std::string why;
        if (!Arpg::Monsters::SpawnGoblin(p, why))
            return Fail(handler, why);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), why.c_str());
        return true;
    }

    // .arpg goblin hit <char>   the character deals 5% of the goblin's health (starts its escape timer)
    bool HandleGoblinHit(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg goblin hit <char>");
        if (!p)
            return false;
        Creature* c = Arpg::Monsters::LastGoblinOf(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live goblin");
        p->DealDamage(c, std::max<uint32>(1, c->GetMaxHealth() / 20));
        handler->PSendSysMessage("ok %s", Arpg::Monsters::DescribeGoblin(p).c_str());
        return true;
    }

    bool HandleGoblinKill(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg goblin kill <char>");
        if (!p)
            return false;
        Creature* c = Arpg::Monsters::LastGoblinOf(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live goblin");
        c->SetLootRecipient(p);
        p->Kill(c);
        uint32 items = 0;
        for (LootItem const& li : c->loot.items)
            if (!li.is_looted)
                ++items;
        handler->PSendSysMessage("ok %s killed goblin loot_items=%u gold=%u", p->GetName().c_str(), items, c->loot.gold);
        return true;
    }

    bool HandleGoblinLoot(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg goblin loot <char>");
        if (!p)
            return false;
        Creature* c = Arpg::Monsters::LastGoblinOf(p);
        if (!c || c->IsAlive())
            return Fail(handler, "no dead goblin");
        p->SetLootGUID(c->GetGUID());
        uint32 n = 0;
        for (uint8 i = 0; i < uint8(c->loot.items.size()); ++i)
            if (!c->loot.items[i].is_looted && !c->loot.items[i].currency)
            {
                p->StoreLootItem(i, &c->loot, c);
                ++n;
            }
        uint32 gold = c->loot.gold;
        if (gold)
        {
            p->ModifyMoney(gold);
            c->loot.gold = 0;
        }
        p->SetLootGUID(ObjectGuid::Empty);
        handler->PSendSysMessage("ok %s looted=%u gold=%u", p->GetName().c_str(), n, gold);
        return true;
    }

    bool HandleGoblinInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg goblin info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Monsters::DescribeGoblin(p).c_str());
        return true;
    }

    // ---- rifts ----
    bool HandleRiftOpen(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift open <char> <level>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg rift open <char> <level>");
        std::string out;
        if (!Arpg::Dungeons::OpenRift(p, int(Num(t[1])), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    bool HandleRiftClose(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift close <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Dungeons::CloseRift(p).c_str());
        return true;
    }

    bool HandleRiftInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Dungeons::DescribeRift(p).c_str());
        return true;
    }

    // .arpg rift finish <char> <elapsedSeconds>   as if the final boss died now after that many seconds
    bool HandleRiftFinish(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift finish <char> <seconds>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg rift finish <char> <seconds>");
        std::string out;
        if (!Arpg::Dungeons::FinishRift(p, int(Num(t[1])), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    bool HandleRiftKey(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift key <char> <level>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg rift key <char> <level>");
        Arpg::Dungeons::SetKeyLevel(p, int(Num(t[1])));
        handler->PSendSysMessage("ok %s", Arpg::Dungeons::DescribeRift(p).c_str());
        return true;
    }

    bool HandleRiftDeath(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg rift death <char>");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Dungeons::AddRiftDeath(p, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // ---- the Gauntlet (m83) ----
    // .arpg gauntlet enter <char> [new] | leave | info | spots | die <char> | go <char> <spot>
    bool HandleGauntletEnter(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet enter <char> [new]");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Dungeons::EnterGauntlet(p, t.size() > 1 && t[1] == "new", out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    bool HandleGauntletLeave(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet leave <char>");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Dungeons::LeaveGauntlet(p, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    bool HandleGauntletInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Dungeons::DescribeGauntlet(p).c_str());
        return true;
    }

    bool HandleGauntletSpots(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet spots <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Dungeons::DescribeGauntletSpots(p).c_str());
        return true;
    }

    bool HandleGauntletGo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet go <char> <spot>");
        if (!p)
            return false;
        std::string out;
        if (t.size() != 2 || !Arpg::Dungeons::GauntletGo(p, int(Num(t[1])), out))
            return Fail(handler, out.empty() ? "usage: .arpg gauntlet go <char> <spot>" : out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    bool HandleGauntletDie(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg gauntlet die <char>");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Dungeons::GauntletDie(p, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // player: .gauntlet enter | new | leave
    bool MyGauntlet(ChatHandler* handler, int what)
    {
        Player* p = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!p)
            return false;
        std::string out;
        if (!(what == 2 ? Arpg::Dungeons::LeaveGauntlet(p, out) : Arpg::Dungeons::EnterGauntlet(p, what == 1, out)))
            return Fail(handler, out);
        return true;
    }
    bool HandleMyGauntletEnter(ChatHandler* handler, char const* /*args*/) { return MyGauntlet(handler, 0); }
    bool HandleMyGauntletNew(ChatHandler* handler, char const* /*args*/) { return MyGauntlet(handler, 1); }
    bool HandleMyGauntletLeave(ChatHandler* handler, char const* /*args*/) { return MyGauntlet(handler, 2); }

    // ---- player: .rift info | open <n> | close | data ----
    bool HandleMyRiftInfo(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!p)
            return false;
        handler->PSendSysMessage("%s (levels you can open: %s)", Arpg::Dungeons::DescribeRift(p).c_str(), Arpg::Dungeons::OfferedLevels(p).c_str());
        return true;
    }

    bool HandleMyRiftOpen(ChatHandler* handler, char const* args)
    {
        Player* p = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        int level = t.empty() ? Arpg::Dungeons::KeyLevel(p) : int(Num(t[0]));
        std::string out;
        if (!Arpg::Dungeons::OpenRift(p, level, out))
            return Fail(handler, out);
        return true;
    }

    bool HandleMyRiftClose(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Dungeons::CloseRift(p).c_str());
        return true;
    }

    bool HandleMyRiftData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Dungeons::DataLine(p).c_str());
        return true;
    }

    class arpg_m9_commandscript : public CommandScript
    {
    public:
        arpg_m9_commandscript() : CommandScript("arpg_m9_commandscript") { }

        std::vector<ChatCommand> GetCommands() const override
        {
            static std::vector<ChatCommand> riftTable =
            {
                { "info",  &HandleMyRiftInfo,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "open",  &HandleMyRiftOpen,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "close", &HandleMyRiftClose, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "data",  &HandleMyRiftData,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            };
            static std::vector<ChatCommand> gauntletTable =
            {
                { "enter", &HandleMyGauntletEnter, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "new",   &HandleMyGauntletNew,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "leave", &HandleMyGauntletLeave, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            };
            static std::vector<ChatCommand> commandTable =
            {
                { "gauntlet", gauntletTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "rift", riftTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            };
            return commandTable;
        }
    };
}

namespace Arpg::Commands
{
    std::vector<ChatCommand> const& CharmTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "give",  &HandleCharmGive,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleCharmInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "pouch", &HandleCharmPouch, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "move",  &HandleCharmMove,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "bags",  &HandleCharmBags,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    // ---- stacks (m9-stacks-trainer) ----
    bool HandleStacksInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
            return Fail(handler, "usage: .arpg stacks info <itemId>");
        handler->PSendSysMessage("ok %s", Arpg::Items::DescribeStack(uint32(Num(t[0]))).c_str());
        return true;
    }

    // .arpg stacks give <char> <itemId> <count>   one store of <count> items (no roll): stack = the size of the stack made.
    bool HandleStacksGive(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg stacks give <char> <itemId> <count>");
        if (!p)
            return false;
        if (t.size() != 3)
            return Fail(handler, "usage: .arpg stacks give <char> <itemId> <count>");
        bool mailed = false;
        Item* item = Arpg::Loot::GiveItem(p, Num(t[1]), Num(t[2]), 0, "Stack test", mailed, false);
        if (!item)
            return Fail(handler, "could not give the item");
        handler->PSendSysMessage("ok %s stack=%u mailed=%u", p->GetName().c_str(), item->GetCount(), mailed ? 1u : 0u);
        return true;
    }

    // .arpg stacks bonding <itemId>          the item's binding now and stock (no-soulbound, 2026-11-29)
    bool HandleStacksBonding(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
            return Fail(handler, "usage: .arpg stacks bonding <itemId>");
        handler->PSendSysMessage("ok %s", Arpg::Items::DescribeBonding(Num(t[0])).c_str());
        return true;
    }

    // .arpg stacks bound <char> <itemId>     gives the item, reports whether it is soulbound, frees bound ones (login path)
    bool HandleStacksBound(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = Online(handler, t, "usage: .arpg stacks bound <char> <itemId>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg stacks bound <char> <itemId>");
        bool mailed = false;
        Item* item = Arpg::Loot::GiveItem(p, Num(t[1]), 1, 0, "Binding test", mailed, false);
        if (!item)
            return Fail(handler, "could not give the item");
        bool const bound = item->IsSoulBound();
        int const freed = Arpg::Items::UnbindItems(p);
        handler->PSendSysMessage("ok %s item=%u soulbound=%u freed=%d", p->GetName().c_str(), Num(t[1]), bound ? 1u : 0u, freed);
        return true;
    }

    bool HandleStacksApply(ChatHandler* handler, char const* /*args*/)
    {
        handler->PSendSysMessage("ok %s", Arpg::Items::ApplyStacks().c_str());
        return true;
    }

    std::vector<ChatCommand> const& StackTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "info",  &HandleStacksInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "apply", &HandleStacksApply, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "give",  &HandleStacksGive,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "bonding", &HandleStacksBonding, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "bound", &HandleStacksBound, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& ShrineTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "spawn", &HandleShrineSpawn, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "use",   &HandleShrineUse,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleShrineInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "clear", &HandleShrineClear, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& StationTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "spawn", &HandleStationSpawn, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleStationInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "clear", &HandleStationClear, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "focus", &HandleStationFocus, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "tools", &HandleStationTools, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& VowTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "set",  &HandleVowSet,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info", &HandleVowInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "list", &HandleVowList, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "cast", &HandleVowCast, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "check", &HandleVowCheck, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "data", &HandleVowData, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& GoblinTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "spawn", &HandleGoblinSpawn, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "hit",   &HandleGoblinHit,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "kill",  &HandleGoblinKill,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "loot",  &HandleGoblinLoot,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleGoblinInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& GauntletTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "enter", &HandleGauntletEnter, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "leave", &HandleGauntletLeave, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleGauntletInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "spots", &HandleGauntletSpots, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "go",    &HandleGauntletGo,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "die",   &HandleGauntletDie,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }

    std::vector<ChatCommand> const& RiftTable()
    {
        static std::vector<ChatCommand> t =
        {
            { "open",   &HandleRiftOpen,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "close",  &HandleRiftClose,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",   &HandleRiftInfo,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "finish", &HandleRiftFinish, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "key",    &HandleRiftKey,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "death",  &HandleRiftDeath,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        return t;
    }
}

void AddSC_arpg_m9_commandscript()
{
    new arpg_m9_commandscript();
}
