#include "Loot/Exotic.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/AffixEffects.h"
#include "Core/AffixValue.h"
#include "Core/DisplayEnchant.h"
#include "Loot/AffixEffects.h"
#include "Loot/AffixStats.h"
#include "Loot/GiveItem.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"
#include "Random.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <unordered_map>

namespace
{
    using Arpg::Loot::ExoticDef;
    using Arpg::Loot::ExoticRoll;
    using Arpg::Loot::EffectLine;

    std::mutex g_lock;
    std::vector<ExoticDef> g_defs;                                   // Workbench order
    std::map<int, ExoticDef> g_byIdx;
    std::map<uint32, int> g_byGemItem;                               // gem item id -> effect index
    std::unordered_map<uint32, ExoticRoll> g_gems;                   // gem item guid -> roll
    std::unordered_map<uint32, std::map<uint8, ExoticRoll>> g_sockets; // item guid -> socket -> roll
    std::unordered_map<uint32, ExoticRoll> g_enchants;               // item guid -> roll
    // SocketGems -> SocketGemsDone: what goes into each socket of the item being socketed (player guid key).
    struct Pending { uint32 item = 0; bool set[3] = {}; bool exotic[3] = {}; ExoticRoll roll[3]; uint32 gemGuid[3] = {}; };
    std::unordered_map<uint64, Pending> g_pending;
    std::unordered_map<uint64, uint32> g_lastGem;                    // player guid -> last exotic gem made (tests)

    ExoticRoll RowRoll(Field* f, int col)
    {
        ExoticRoll r;
        r.effectIdx = int(f[col].GetUInt8());
        r.rank = int(f[col + 1].GetUInt8());
        r.value = f[col + 2].GetInt32();
        r.damage = f[col + 3].GetInt32();
        return r;
    }

    std::string Text(ExoticRoll const& r)
    {
        return std::string(Arpg::Core::EffectName(Arpg::Core::Effect(r.effectIdx))) + ":r" + std::to_string(r.rank) + ":" +
            std::to_string(r.value) + ":" + std::to_string(r.damage);
    }

    uint32 DisplayIdOf(ExoticRoll const& r)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        return s.displayEnabled ? Arpg::Core::EffectDisplayId(s.displayEffectBase, r.effectIdx, r.value) : 0;
    }

    // Effects already worn in exotic gem sockets, except the sockets of `skipItem` that are being replaced.
    bool EffectWornInGem(Player* p, int effectIdx, uint32 skipItem, bool const* replaced)
    {
        std::lock_guard<std::mutex> l(g_lock);
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                auto s = g_sockets.find(it->GetGUID().GetCounter());
                if (s == g_sockets.end())
                    continue;
                for (auto const& [sock, roll] : s->second)
                    if (roll.effectIdx == effectIdx && !(it->GetGUID().GetCounter() == skipItem && sock < 3 && replaced[sock]))
                        return true;
            }
        return false;
    }

    bool SocketGemsHook(Player* p, Item* target, Item* const* gems)
    {
        if (!p || !target)
            return true;
        Pending pend;
        pend.item = target->GetGUID().GetCounter();
        bool replaced[3] = {};
        for (int i = 0; i < 3; ++i)
            replaced[i] = gems[i] != nullptr;
        for (int i = 0; i < 3; ++i)
        {
            if (!gems[i])
                continue;
            pend.set[i] = true;
            int idx = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto g = g_byGemItem.find(gems[i]->GetEntry());
                if (g != g_byGemItem.end())
                    idx = g->second;
            }
            if (!idx)
                continue;                                    // a normal gem: replaces an exotic one, if any
            ExoticRoll r;
            if (!Arpg::Loot::GemRoll(gems[i]->GetGUID().GetCounter(), r))
            {
                // a gem made by .additem or before its roll was saved: rank 1, middle of the window
                Arpg::Loot::RollExotic(idx, 10, r);
            }
            // Unique-Equipped per effect (owner 2026-12-10): one of each exotic effect in gems - on this item (other new gems,
            // kept sockets) and, for a worn item, on the rest of the equipment.
            bool clash = false;
            for (int j = 0; j < 3; ++j)
                if (j != i && pend.exotic[j] && pend.roll[j].effectIdx == idx)
                    clash = true;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto s = g_sockets.find(pend.item);
                if (s != g_sockets.end())
                    for (auto const& [sock, roll] : s->second)
                        if (sock < 3 && !replaced[sock] && roll.effectIdx == idx)
                            clash = true;
            }
            if (!clash && target->IsEquipped())
                clash = EffectWornInGem(p, idx, pend.item, replaced);
            if (clash)
            {
                ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000You already have that exotic gem socketed.|r");
                Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "exotic socket refused effect=" +
                    std::string(Arpg::Core::EffectName(Arpg::Core::Effect(idx))) + " (unique-equipped)");
                return false;
            }
            pend.exotic[i] = true;
            pend.roll[i] = r;
            pend.gemGuid[i] = gems[i]->GetGUID().GetCounter();
        }
        std::lock_guard<std::mutex> l(g_lock);
        g_pending[p->GetGUID().GetCounter()] = pend;
        return true;
    }

    void SocketGemsDoneHook(Player* p, Item* target)
    {
        if (!p || !target)
            return;
        Pending pend;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_pending.find(p->GetGUID().GetCounter());
            if (it == g_pending.end() || it->second.item != target->GetGUID().GetCounter())
                return;
            pend = it->second;
            g_pending.erase(it);
        }
        uint32 const guid = pend.item;
        bool worn = target->IsEquipped();
        bool changed = false;
        // Lines come off with the old sockets and go on with the new ones (AffixStats keeps what it applied per item).
        std::vector<std::pair<int, ExoticRoll>> placed;
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (int i = 0; i < 3; ++i)
            {
                if (!pend.set[i])
                    continue;
                auto& socks = g_sockets[guid];
                if (socks.erase(uint8(i)))
                    changed = true;
                if (pend.exotic[i])
                {
                    socks[uint8(i)] = pend.roll[i];
                    placed.push_back({ i, pend.roll[i] });
                    g_gems.erase(pend.gemGuid[i]);
                    changed = true;
                }
                if (socks.empty())
                    g_sockets.erase(guid);
            }
        }
        if (!changed)
            return;
        auto trans = CharacterDatabase.BeginTransaction();
        for (int i = 0; i < 3; ++i)
            if (pend.set[i])
                trans->PAppend("DELETE FROM item_instance_arpg_socket WHERE item_guid = %u AND socket = %u", guid, uint32(i));
        for (auto const& [i, r] : placed)
        {
            trans->PAppend("INSERT INTO item_instance_arpg_socket (item_guid, socket, effect_idx, `rank`, value, damage) VALUES (%u, %u, %u, %u, %d, %d)",
                guid, uint32(i), uint32(r.effectIdx), uint32(r.rank), r.value, r.damage);
            trans->PAppend("DELETE FROM item_instance_arpg_gem WHERE item_guid = %u", pend.gemGuid[i]);
            // The socket shows the rolled chance (our effect display row) instead of the gem's generic text.
            if (uint32 d = DisplayIdOf(r))
                target->SetEnchantment(EnchantmentSlot(SOCK_ENCHANTMENT_SLOT + i), d, 0, 0, p->GetGUID());
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "exotic socketed item=" + std::to_string(guid) + " socket=" +
                std::to_string(i) + " " + Text(r));
        }
        CharacterDatabase.CommitTransaction(trans);
        target->SetState(ITEM_CHANGED, p);
        if (worn)
            Arpg::Loot::ReapplyItemLines(p, target);
    }
}

namespace Arpg::Loot
{
    std::string LoadExotic()
    {
        CharacterDatabase.DirectExecute("DELETE g FROM item_instance_arpg_gem g LEFT JOIN item_instance i ON i.guid = g.item_guid WHERE i.guid IS NULL");
        CharacterDatabase.DirectExecute("DELETE s FROM item_instance_arpg_socket s LEFT JOIN item_instance i ON i.guid = s.item_guid WHERE i.guid IS NULL");
        CharacterDatabase.DirectExecute("DELETE e FROM item_instance_arpg_enchant e LEFT JOIN item_instance i ON i.guid = e.item_guid WHERE i.guid IS NULL");
        std::vector<ExoticDef> defs;
        if (QueryResult r = WorldDatabase.Query("SELECT effect_idx, effect, gem_item, name, label, enchant_slots FROM arpg_exotic ORDER BY effect_idx"))
            do
            {
                Field* f = r->Fetch();
                ExoticDef d;
                d.effectIdx = int(f[0].GetUInt8());
                d.effect = f[1].GetString();
                d.gemItem = f[2].GetUInt32();
                d.name = f[3].GetString();
                d.label = f[4].GetString();
                d.enchantSlots = f[5].GetUInt32();
                if (Core::EffectFromName(d.effect) != Core::Effect(d.effectIdx))
                {
                    TC_LOG_ERROR("server.loading", "mod_arpg: arpg_exotic %s has index %d, the code says %d - skipped", d.effect.c_str(),
                        d.effectIdx, int(Core::EffectFromName(d.effect)));
                    continue;
                }
                defs.push_back(d);
            } while (r->NextRow());
        std::unordered_map<uint32, ExoticRoll> gems, enchants;
        std::unordered_map<uint32, std::map<uint8, ExoticRoll>> sockets;
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, effect_idx, `rank`, value, damage FROM item_instance_arpg_gem"))
            do { Field* f = r->Fetch(); gems[f[0].GetUInt32()] = RowRoll(f, 1); } while (r->NextRow());
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, socket, effect_idx, `rank`, value, damage FROM item_instance_arpg_socket"))
            do { Field* f = r->Fetch(); sockets[f[0].GetUInt32()][f[1].GetUInt8()] = RowRoll(f, 2); } while (r->NextRow());
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid, effect_idx, `rank`, value, damage FROM item_instance_arpg_enchant"))
            do { Field* f = r->Fetch(); enchants[f[0].GetUInt32()] = RowRoll(f, 1); } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_defs = defs;
        g_byIdx.clear();
        g_byGemItem.clear();
        for (ExoticDef const& d : defs)
        {
            g_byIdx[d.effectIdx] = d;
            g_byGemItem[d.gemItem] = d.effectIdx;
        }
        g_gems = std::move(gems);
        g_sockets = std::move(sockets);
        g_enchants = std::move(enchants);
        std::string msg = "exotic effects=" + std::to_string(g_defs.size()) + " gems=" + std::to_string(g_gems.size()) +
            " socketed_items=" + std::to_string(g_sockets.size()) + " enchants=" + std::to_string(g_enchants.size());
        TC_LOG_INFO("server.loading", "mod_arpg: %s", msg.c_str());
        return msg;
    }

    std::vector<ExoticDef> ExoticDefs()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_defs;
    }

    bool ExoticByIdx(int effectIdx, ExoticDef& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_byIdx.find(effectIdx);
        if (it == g_byIdx.end())
            return false;
        out = it->second;
        return true;
    }

    ExoticWindow ExoticWindowFor(int effectIdx, int bracket)
    {
        ExoticWindow w;
        ExoticDef d;
        if (!ExoticByIdx(effectIdx, d))
            return w;
        Core::ProcRankTable const pr = ProcRanks();
        w.rank = Core::ProcRankForBracket(pr, bracket);
        Core::Effect const e = Core::Effect(effectIdx);
        Core::ProcKind const kind = Core::ProcKindOf(e);
        if (kind != Core::ProcKind::None)
        {
            Core::ProcRank const& row = pr.Row(kind, w.rank);
            w.valueMin = row.chanceMin;
            w.valueMax = row.chanceMax;
            if (e != Core::Effect::CrushingBlowPct)
            {
                w.damageMin = Core::RollProcDamage(pr, row, 0.0);
                w.damageMax = Core::RollProcDamage(pr, row, 1.0);
            }
            return w;
        }
        Core::TierRange range{ 0.0f, 0.0f };
        if (AffixRangeFor(d.effect, std::min(w.rank, 5) + (w.rank > 5 ? 1 : 0), range))
        {
            w.valueMin = Core::RoundToTenths(Core::PercentValue(range, 0.0));
            w.valueMax = Core::RoundToTenths(Core::PercentValue(range, 1.0));
        }
        return w;
    }

    bool RollExotic(int effectIdx, int bracket, ExoticRoll& out)
    {
        ExoticDef d;
        if (!ExoticByIdx(effectIdx, d))
            return false;
        Core::ProcRankTable const pr = ProcRanks();
        out = ExoticRoll();
        out.effectIdx = effectIdx;
        out.rank = Core::ProcRankForBracket(pr, bracket);
        Core::Effect const e = Core::Effect(effectIdx);
        Core::ProcKind const kind = Core::ProcKindOf(e);
        if (kind != Core::ProcKind::None)
        {
            Core::ProcRank const& row = pr.Row(kind, out.rank);
            out.value = Core::RollProcChance(row, rand_norm());
            if (e != Core::Effect::CrushingBlowPct)
                out.damage = Core::RollProcDamage(pr, row, rand_norm());
            return true;
        }
        Core::TierRange range{ 0.0f, 0.0f };
        if (!AffixRangeFor(d.effect, std::min(out.rank, 5) + (out.rank > 5 ? 1 : 0), range))
            return false;
        out.value = Core::RoundToTenths(Core::PercentValue(range, rand_norm()));
        return out.value > 0;
    }

    std::vector<EffectLine> ExoticLines(uint32 itemGuid)
    {
        std::vector<EffectLine> out;
        std::lock_guard<std::mutex> l(g_lock);
        auto s = g_sockets.find(itemGuid);
        if (s != g_sockets.end())
            for (auto const& [sock, r] : s->second)
                out.push_back({ r.effectIdx, r.value, r.damage });
        auto e = g_enchants.find(itemGuid);
        if (e != g_enchants.end())
            out.push_back({ e->second.effectIdx, e->second.value, e->second.damage });
        return out;
    }

    Item* MakeExoticGem(Player* player, ExoticRoll const& roll, bool& mailed)
    {
        ExoticDef d;
        if (!player || !ExoticByIdx(roll.effectIdx, d))
            return nullptr;
        Item* gem = GiveItem(player, d.gemItem, 1, 0, "Workbench", mailed, false);
        if (!gem)
            return nullptr;
        uint32 const guid = gem->GetGUID().GetCounter();
        CharacterDatabase.DirectPExecute("REPLACE INTO item_instance_arpg_gem (item_guid, effect_idx, `rank`, value, damage) VALUES (%u, %u, %u, %d, %d)",
            guid, uint32(roll.effectIdx), uint32(roll.rank), roll.value, roll.damage);
        std::lock_guard<std::mutex> l(g_lock);
        g_gems[guid] = roll;
        g_lastGem[player->GetGUID().GetCounter()] = guid;
        return gem;
    }

    bool ExoticEnchantFits(int effectIdx, Item const* item)
    {
        ExoticDef d;
        if (!item || !ExoticByIdx(effectIdx, d))
            return false;
        uint32 const group = AffixSlotGroup(item->GetTemplate());
        return group && (d.enchantSlots & group);
    }

    bool ApplyExoticEnchant(Player* player, Item* item, ExoticRoll const& roll, std::string& why)
    {
        if (!player || !item)
        {
            why = "No item.";
            return false;
        }
        if (!ExoticEnchantFits(roll.effectIdx, item))
        {
            why = "Not on this slot.";
            return false;
        }
        bool const worn = item->IsEquipped();
        if (worn)
            player->ApplyEnchantment(item, PERM_ENCHANTMENT_SLOT, false);   // an old real enchant's stats come off
        uint32 const guid = item->GetGUID().GetCounter();
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_enchants[guid] = roll;
        }
        CharacterDatabase.DirectPExecute("REPLACE INTO item_instance_arpg_enchant (item_guid, effect_idx, `rank`, value, damage) VALUES (%u, %u, %u, %d, %d)",
            guid, uint32(roll.effectIdx), uint32(roll.rank), roll.value, roll.damage);
        item->SetEnchantment(PERM_ENCHANTMENT_SLOT, DisplayIdOf(roll), 0, 0, player->GetGUID());   // shows the rolled chance
        item->SetState(ITEM_CHANGED, player);
        if (worn)
            ReapplyItemLines(player, item);
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "exotic enchanted item=" + std::to_string(guid) + " " + Text(roll));
        return true;
    }

    uint32 LastExoticGem(Player* player)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = player ? g_lastGem.find(player->GetGUID().GetCounter()) : g_lastGem.end();
        return it == g_lastGem.end() ? 0 : it->second;
    }

    bool GemRoll(uint32 gemItemGuid, ExoticRoll& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_gems.find(gemItemGuid);
        if (it == g_gems.end())
            return false;
        out = it->second;
        return true;
    }

    std::string DescribeExotic(Item const* item)
    {
        if (!item)
            return "none";
        uint32 const guid = item->GetGUID().GetCounter();
        std::string out;
        std::lock_guard<std::mutex> l(g_lock);
        if (auto g = g_gems.find(guid); g != g_gems.end())
            out += " gem=" + Text(g->second);
        if (auto s = g_sockets.find(guid); s != g_sockets.end())
            for (auto const& [sock, r] : s->second)
                out += " socket" + std::to_string(sock) + "=" + Text(r);
        if (auto e = g_enchants.find(guid); e != g_enchants.end())
            out += " enchant=" + Text(e->second);
        return out.empty() ? "none" : out.substr(1);
    }

    void InstallExotic()
    {
        ArpgHooks::SocketGems = &SocketGemsHook;
        ArpgHooks::SocketGemsDone = &SocketGemsDoneHook;
    }
}
