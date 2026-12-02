// Swing log (change c2-swing-log, owner 2026-12-02: a Death Knight lost auto-attack after swapping a weapon and a belt at a
// vendor; a relog fixes it). Arpg.Test.SwingLog = 1: for real players, the server log gets one line per attack / stop-attack /
// equip / swap / sell packet the client sends (with the character's state at that moment), and the attack answers the server
// sends (start, stop, swing error) for a few seconds after it. Tells "the client stopped asking" from "the server refused".
#ifndef ARPG_CHARACTER_SWINGLOG_H
#define ARPG_CHARACTER_SWINGLOG_H

#include <string>

class Player;

namespace Arpg::Character
{
    void InstallSwingLog();
    // Writes the player's last packets (both directions) to <LogsDir>/flight/<name>-<time>.txt. automatic: at most once per
    // 10 min per player. Returns a one-line result for the GM command / log.
    std::string FlightDump(Player* player, std::string const& reason, bool automatic);
}

#endif
