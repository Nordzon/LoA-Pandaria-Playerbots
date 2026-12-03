#include "Items/HotfixFresh.h"

#include "ArpgConfig.h"

#include "ArpgHooks.h"

#include <ctime>

namespace
{
    uint32 HotfixTimestamp(uint32 stored)
    {
        return sArpgConfig.Get().m9.hotfixFreshOnLogin ? uint32(time(nullptr)) : stored;
    }
}

namespace Arpg::Items
{
    void InstallHotfixFresh()
    {
        ArpgHooks::HotfixTimestamp = &HotfixTimestamp;
    }
}
