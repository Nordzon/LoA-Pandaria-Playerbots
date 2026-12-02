// Swing log (change c2-swing-log, owner 2026-12-02: a Death Knight lost auto-attack after swapping a weapon and a belt at a
// vendor; a relog fixes it). Arpg.Test.SwingLog = 1: for real players, the server log gets one line per attack / stop-attack /
// equip / swap / sell packet the client sends (with the character's state at that moment), and the attack answers the server
// sends (start, stop, swing error) for a few seconds after it. Tells "the client stopped asking" from "the server refused".
#ifndef ARPG_CHARACTER_SWINGLOG_H
#define ARPG_CHARACTER_SWINGLOG_H

namespace Arpg::Character
{
    void InstallSwingLog();
}

#endif
