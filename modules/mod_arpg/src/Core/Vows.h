// Vows (change m17-vows): selectable play-style powers with a price. Pure rules, no game headers.
#ifndef ARPG_CORE_VOWS_H
#define ARPG_CORE_VOWS_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Arpg::Core
{
    // How many Vow slots a character has at `level`: 0 below minLevel, 1 from minLevel, 2 from secondLevel
    // (secondLevel 0 = never a second slot).
    int VowSlotsAt(int level, int minLevel, int secondLevel);

    // Seconds until the character may switch a Vow again (0 = now). lastSwitch 0 = never switched.
    uint32_t VowSwitchWait(uint64_t now, uint64_t lastSwitch, uint32_t cooldown);

    // The carrier auras of all sworn Vows: amounts on the same spell add up (Glass Cannon +20 and Juggernaut -20 on the
    // damage-done aura = 0, which means "no aura"). Input: (spell, amount) pairs of every sworn Vow.
    std::map<uint32_t, int32_t> SumVowAuras(std::vector<std::pair<uint32_t, int32_t>> const& parts);

    // A heal from someone else after the receiver's Vow: pct = Vow change in percent (-30 = 30% less). Never below 0.
    uint32_t ScaleExternalHeal(uint32_t heal, int32_t pct);

    // m17b: does a character of class `cls` (CLASS_* id) in talent spec `spec` (ChrSpecialization id, 0 = none yet) spend
    // mana? Warrior, Rogue, Hunter, Death Knight never; Druid not as Feral (103) / Guardian (104); Monk only as Mistweaver (270).
    bool SpecUsesMana(int cls, uint32_t spec);
    // May that character swear a Vow with arpg_vow.requires `req` ('' | 'mana' | 'no_mana')? Unknown rules refuse.
    bool VowAllowed(std::string const& req, int cls, uint32_t spec);
}

#endif
