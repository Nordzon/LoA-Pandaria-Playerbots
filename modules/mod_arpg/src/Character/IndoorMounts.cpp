#include "Character/IndoorMounts.h"

#include "ArpgConfig.h"
#include "DatabaseEnv.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <map>
#include <set>

namespace
{
    std::map<SpellInfo*, uint32> g_changed;   // SpellInfo -> its Attributes before we touched it (world thread only)

    template <class F> void ForEachVariant(uint32 id, F&& f)
    {
        std::set<SpellInfo const*> seen;
        for (uint32 d = 0; d < MAX_DIFFICULTY; ++d)
            if (SpellInfo const* info = sSpellMgr->GetSpellInfo(id, Difficulty(d)))
                if (seen.insert(info).second)
                    f(const_cast<SpellInfo*>(info));
    }
}

namespace Arpg::Character
{
    std::string ApplyIndoorMounts()
    {
        for (auto const& kv : g_changed)
            kv.first->Attributes = kv.second;
        g_changed.clear();
        if (!sArpgConfig.Get().mountIndoorGround)
            return "indoor mounts: off";
        uint32 rows = 0, cleared = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id FROM arpg_indoor_mount"))
            do
            {
                ++rows;
                ForEachVariant(r->Fetch()[0].GetUInt32(), [&](SpellInfo* info)
                {
                    if (!(info->Attributes & SPELL_ATTR0_OUTDOORS_ONLY))
                        return;
                    g_changed.emplace(info, info->Attributes);
                    info->Attributes &= ~uint32(SPELL_ATTR0_OUTDOORS_ONLY);
                    ++cleared;
                });
            } while (r->NextRow());
        return "indoor mounts=" + std::to_string(rows) + " cleared=" + std::to_string(cleared);
    }

    bool IsOutdoorsOnly(uint32 spellId)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
        return info && (info->Attributes & SPELL_ATTR0_OUTDOORS_ONLY);
    }
}
