// m27-alt-catchup: level options for raising an alt and flight-path nodes in a saved taxi mask. No game headers.
#ifndef ARPG_CORE_ALT_CATCHUP_H
#define ARPG_CORE_ALT_CATCHUP_H

#include <cstdint>
#include <string>
#include <vector>

namespace Arpg::Core
{
    // Levels a character at `current` may be raised to: every multiple of `step` above `current` up to `accountMax`, plus
    // `accountMax` itself when it is not a multiple. `accountMax` is first capped at `maxLevel`. Empty when nothing is higher.
    std::vector<int> AltLevelOptions(int current, int accountMax, int step, int maxLevel);

    // Flight-path node ids set in a saved taxi mask ("34 0 0 2 ...": byte i bit b = node i * 8 + b + 1), ascending.
    std::vector<uint32_t> TaxiMaskNodes(std::string const& mask);
}

#endif
