// Superunique Lob rules (change m19-superunique-lob).
#include "TestHarness.h"
#include "Lob.h"

#include <set>

using namespace Arpg::Core;

TEST(lob_colour_names_round_trip)
{
    for (int i = 0; i < int(LobColour::Count); ++i)
    {
        LobColour c;
        CHECK(LobColourFromName(LobColourName(LobColour(i)), c));
        CHECK(int(c) == i);
    }
    LobColour c;
    CHECK(!LobColourFromName("purple", c));
}

TEST(lob_colour_from_name_words)
{
    CHECK(LobColourFor("Blazewing", 4, 1) == LobColour::Embers);
    CHECK(LobColourFor("Glacial Spirit", 4, 1) == LobColour::Frost);
    CHECK(LobColourFor("Storm Revenant", 4, 1) == LobColour::Storm);
    CHECK(LobColourFor("Darkmist Widow", 1, 1) == LobColour::Venom);       // venom words before shadow words
    CHECK(LobColourFor("Dreadwhisper", 6, 1) == LobColour::Shadow);
    CHECK(LobColourFor("Blackfathom Tide Priestess", 7, 1) == LobColour::Frost);   // "tide" (frost) before "priest"
    CHECK(LobColourFor("Akubar the Seer", 7, 1) == LobColour::Radiance);
}

TEST(lob_colour_from_creature_type)
{
    CHECK(LobColourFor("Rattleskew", 6, 1) == LobColour::Shadow);          // undead
    CHECK(LobColourFor("Kraator", 3, 1) == LobColour::Embers);              // demon
    CHECK(LobColourFor("Rumbler", 4, 1) == LobColour::Storm);               // elemental
    CHECK(LobColourFor("Gruff", 1, 1) == LobColour::Venom);                 // beast
}

TEST(lob_colour_stable_and_spread_for_humanoids)
{
    std::set<int> seen;
    for (uint32_t id = 1; id < 200; ++id)
    {
        LobColour const a = LobColourFor("Brack", 7, id);
        CHECK(a == LobColourFor("Brack", 7, id));
        seen.insert(int(a));
    }
    CHECK_EQ(seen.size(), size_t(LobColour::Count));
}

TEST(lob_next_throw_in_window)
{
    CHECK_EQ(LobNextAt(1000, 5000, 10000, 0.0), 6000u);
    CHECK_EQ(LobNextAt(1000, 5000, 10000, 1.0), 11000u);
    CHECK_EQ(LobNextAt(1000, 5000, 10000, 0.5), 8500u);
    CHECK_EQ(LobNextAt(0, 7000, 3000, 0.5), 7000u);                         // max below min: min
}

TEST(lob_pool_inside_and_tick)
{
    CHECK(InsidePool(0, 0, 8, 7.9f, 0));
    CHECK(InsidePool(0, 0, 8, 5, 5));
    CHECK(!InsidePool(0, 0, 8, 6, 6));
    CHECK_EQ(LobTick(10000, 10, false, 50), 1000u);
    CHECK_EQ(LobTick(10000, 10, true, 50), 500u);
    CHECK_EQ(LobTick(5, 10, false, 50), 1u);                                // at least 1
    CHECK_EQ(LobTick(10000, 0, false, 50), 0u);
}

TEST(lob_pick_from_list)
{
    CHECK_EQ(LobPick("910200,910201, 910202 ,910203,910204,910205", LobColour::Venom), 910200u);
    CHECK_EQ(LobPick("910200,910201, 910202 ,910203,910204,910205", LobColour::Frost), 910202u);
    CHECK_EQ(LobPick("910200,910201, 910202 ,910203,910204,910205", LobColour::Storm), 910205u);
    CHECK_EQ(LobPick("1,2", LobColour::Shadow), 0u);                        // missing -> 0
    CHECK_EQ(LobPick("", LobColour::Venom), 0u);
}
