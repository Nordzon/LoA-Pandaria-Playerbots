#include "Lob.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace Arpg::Core
{
    namespace
    {
        char const* const Names[] = { "venom", "embers", "frost", "shadow", "radiance", "storm" };

        struct Words { LobColour colour; char const* const* words; };
        char const* const EmberWords[] = { "fire", "flame", "ember", "blaze", "magma", "lava", "scald", "smold", "burn", "ashen", "ash'",
                                           "inferno", "immol", "pyre", "hellf", "hellion", "cinder", "molten", "searing", "scorch", nullptr };
        char const* const FrostWords[] = { "frost", "icy", "iceeya", "glacia", "chill", "cold", "snow", "winter", "frozen", "rime",
                                           "hail", "aqua", "water", "tide", nullptr };
        char const* const StormWords[] = { "storm", "lightning", "thunder", "spark", "tempest", "static", "wind", "huric",
                                           "gale", "sky", "cloud", nullptr };
        char const* const ShadowWords[] = { "shadow", "dark", "void", "dread", "soul", "shade", "night", "death", "doom",
                                            "wraith", "grim", "fear", "nightmare", "dusk", "black", nullptr };
        char const* const RadianceWords[] = { "holy", "light", "sun", "radian", "priest", "seer", "sacred", "dawn",
                                              "bless", "moon", "star", "crystal", "jade", nullptr };
        char const* const VenomWords[] = { "venom", "poison", "plague", "rott", "slime", "sludge", "ooze", "fetid", "bog",
                                           "widow", "spider", "scorp", "blight", "toxic", "putri", "fester", "moss", "mire", nullptr };
        // The first colour (in this order) with a word in the name wins. Words are lower case parts of names.
        Words const Table[] = { { LobColour::Embers, EmberWords }, { LobColour::Frost, FrostWords },
                                { LobColour::Storm, StormWords }, { LobColour::Venom, VenomWords },
                                { LobColour::Shadow, ShadowWords }, { LobColour::Radiance, RadianceWords } };
    }

    char const* LobColourName(LobColour c)
    {
        int const i = int(c);
        return i >= 0 && i < int(LobColour::Count) ? Names[i] : "none";
    }

    bool LobColourFromName(std::string const& name, LobColour& out)
    {
        for (int i = 0; i < int(LobColour::Count); ++i)
            if (name == Names[i])
            {
                out = LobColour(i);
                return true;
            }
        return false;
    }

    LobColour LobColourFor(std::string const& name, uint32_t creatureType, uint32_t id)
    {
        std::string low = name;
        std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        for (Words const& w : Table)
            for (char const* const* p = w.words; *p; ++p)
                if (low.find(*p) != std::string::npos)
                    return w.colour;
        switch (creatureType)
        {
            case 6: case 15: return LobColour::Shadow;            // undead, aberration
            case 3: case 2: return LobColour::Embers;             // demon, dragonkin
            case 4: case 9: case 5: return LobColour::Storm;      // elemental, mechanical, giant
            case 1: return LobColour::Venom;                      // beast
            default: break;
        }
        return LobColour((id * 2654435761u >> 7) % uint32_t(LobColour::Count));
    }

    uint32_t LobNextAt(uint32_t now, uint32_t minMs, uint32_t maxMs, double roll)
    {
        if (maxMs < minMs)
            maxMs = minMs;
        roll = std::clamp(roll, 0.0, 1.0);
        return now + minMs + uint32_t(std::lround(double(maxMs - minMs) * roll));
    }

    bool InsidePool(float cx, float cy, float radius, float x, float y)
    {
        float const dx = x - cx, dy = y - cy;
        return dx * dx + dy * dy <= radius * radius;
    }

    uint32_t LobPick(std::string const& list, LobColour c)
    {
        int idx = 0;
        size_t i = 0;
        while (i < list.size())
        {
            while (i < list.size() && !std::isdigit(static_cast<unsigned char>(list[i])))
                ++i;
            if (i >= list.size())
                break;
            uint64_t v = 0;
            while (i < list.size() && std::isdigit(static_cast<unsigned char>(list[i])))
                v = std::min<uint64_t>(v * 10 + uint64_t(list[i++] - '0'), 0xFFFFFFFFull);
            if (idx++ == int(c))
                return uint32_t(v);
        }
        return 0;
    }

    uint32_t LobTick(uint32_t maxHealth, int pct, bool pet, int petPct)
    {
        uint64_t d = uint64_t(maxHealth) * uint64_t(std::clamp(pct, 0, 100)) / 100;
        if (pet)
            d = d * uint64_t(std::clamp(petPct, 0, 100)) / 100;
        return uint32_t(std::max<uint64_t>(d, maxHealth && pct > 0 ? 1 : 0));
    }
}
