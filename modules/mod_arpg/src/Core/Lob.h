#pragma once
// Superunique Lob (change m19-superunique-lob): a thrown missile (fixed 2 s flight) that leaves a coloured pool. Pure rules.
#include <cstdint>
#include <string>

namespace Arpg::Core
{
    enum class LobColour : int { Venom = 0, Embers = 1, Frost = 2, Shadow = 3, Radiance = 4, Storm = 5, Count = 6 };

    // "venom", "embers", "frost", "shadow", "radiance", "storm" (config keys, commands, test lines).
    char const* LobColourName(LobColour c);
    bool LobColourFromName(std::string const& name, LobColour& out);

    // A Superunique's colour, stable: name words first (fire/flame/ember/magma... -> Embers, frost/ice/glacial... -> Frost,
    // storm/lightning/thunder/spark... -> Storm, shadow/dark/void/dread/soul... -> Shadow, holy/light/sun/radiant... ->
    // Radiance, venom/poison/plague/rot/slime/ooze... -> Venom), then the creature type (undead / aberration -> Shadow,
    // demon / dragonkin -> Embers, elemental / mechanical / giant -> Storm, beast -> Venom), else spread over the six by id.
    LobColour LobColourFor(std::string const& name, uint32_t creatureType, uint32_t id);

    // The next throw: `now` + a delay in [minMs, maxMs] picked with `roll` (0..1).
    uint32_t LobNextAt(uint32_t now, uint32_t minMs, uint32_t maxMs, double roll);

    // Inside a pool (2D): distance from the centre <= radius.
    bool InsidePool(float cx, float cy, float radius, float x, float y);

    // "910200, 910201,..." -> the number for this colour (list in colour order), 0 when missing.
    uint32_t LobPick(std::string const& list, LobColour c);

    // Damage per tick: `pct`% of maximum health, pets `petPct`% of that, at least 1.
    uint32_t LobTick(uint32_t maxHealth, int pct, bool pet, int petPct);
}
