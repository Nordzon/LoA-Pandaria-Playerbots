r"""Checks ArpgUI's spell tooltips (m66) with EVERY ArpgUI file loaded in .toc order and chat filters run as the client runs them: the first
filter that returns true ends the chain. (2026-12-28: Rift.lua took Cooldowns.lua's line, a test of the file alone could not see it.)
Needs: pip install lupa (in a venv). Run: python arpg/scripts/test-addon-tooltips.py"""
import pathlib
from lupa import lua51

root = pathlib.Path(__file__).resolve().parents[1] / "addons" / "ArpgUI"
lua = lua51.LuaRuntime(unpack_returned_tuples=True)
lua.execute(r'''
FILTERS, SENT, HOOKS, FRAMES = {}, {}, {}, {}
-- anything unknown: a value that can be called, indexed, compared as text and does nothing
local any = {}
setmetatable(any, { __index = function() return any end, __call = function() return any end, __newindex = function() end,
    __concat = function() return "" end, __add = function() return 0 end, __sub = function() return 0 end, __mul = function() return 0 end,
    __div = function() return 0 end, __unm = function() return 0 end, __lt = function() return false end, __le = function() return false end })
setmetatable(_G, { __index = function(_, k) if type(k) == "string" and k:find("^[A-Z]") then return any end end })
tinsert, UISpecialFrames, SlashCmdList, hooksecurefunc = table.insert, {}, {}, function() end
function strsplit(sep, s) local t = {} for p in (s .. sep):gmatch("(.-)%" .. sep) do t[#t + 1] = p end return unpack(t) end
function ChatFrame_AddMessageEventFilter(_, f) FILTERS[#FILTERS + 1] = { f, FILE } end
function SendChatMessage(m) SENT[#SENT + 1] = m end
function GetTime() return 100 end
function IsInInstance() return false, "none" end
function IsSpellKnown(id, pet) return pet and id == 999 end
function CreateFrame(_, name)
    local f = setmetatable({ s = {} }, { __index = function() return function() return any end end })
    f.SetScript = function(self, e, fn) self.s[e] = fn end
    f.HookScript = f.SetScript
    if name then _G[name] = f end
    f.file = FILE
    FRAMES[#FRAMES + 1] = f
    return f
end
UIParent, Minimap = CreateFrame(), CreateFrame()
GameTooltip = CreateFrame()
GameTooltip.HookScript = function(_, e, f) if e == "OnTooltipSetSpell" then HOOKS[#HOOKS + 1] = f end end
GameTooltip.GetSpell = function() return "x", nil, ID end
GameTooltip.NumLines = function() return 4 end
local function FS() return { SetText = function(s, t) s.t = t end, GetText = function(s) return s.t end } end
for _, s in ipairs({ "Left", "Right" }) do for i = 1, 5 do _G["GameTooltipText" .. s .. i] = FS() end end
function LINE(m) for _, f in ipairs(FILTERS) do if f[1](nil, nil, m) then return f[2] end end end
function TIP(id, text) ID = id GameTooltipTextRight3.t = text HOOKS[TIPHOOK](GameTooltip)
    return (GameTooltipTextRight3.t:gsub("|cff40ff40", ""):gsub("|r", "")) end
''')
g = lua.globals()
skipped = []
for name in [l.strip() for l in (root / "ArpgUI.toc").read_text(encoding="utf-8").splitlines() if l.strip().endswith(".lua")]:
    g.FILE = name
    try:
        lua.execute((root / name).read_text(encoding="utf-8-sig"))
    except lua51.LuaError as e:
        skipped.append((name, str(e).splitlines()[0]))
    if name == "Cooldowns.lua":
        g.TIPHOOK = len(g.HOOKS)
for s in skipped:
    print("not fully loaded:", *s)
filters = [f[2] for f in g.FILTERS.values()]
print(len(filters), "chat filters:", " ".join(filters))
for need in ("Rift.lua", "Cooldowns.lua", "Workbench.lua", "Mechanics.lua", "Vows.lua", "Loot.lua", "UniqueAlert.lua"):
    assert need in filters, need + " registered no chat filter"

def eq(a, b): assert a == b, "%r is not %r" % (a, b)
eq(g.TIP(105174, "15 sec recharge"), "15 sec recharge")
eq(g.LINE("ARPGR|1300"), "Cooldowns.lua")
eq(g.TIP(105174, "15 sec recharge"), "13.1 sec recharge")
eq(g.LINE("ARPGR|5|7|0|1|5|10|300|0|none"), "Rift.lua")       # a Rift line must not touch the percentage
eq(g.TIP(1122, "10 min cooldown"), "8.7 min cooldown")
eq(g.TIP(103964, "3 sec recharge"), "2.61 sec recharge")
eq(g.TIP(999, "15 sec cooldown"), "15 sec cooldown")
eq(g.LINE("ARPGR|0"), "Cooldowns.lua")
eq(g.TIP(105174, "15 sec recharge"), "15 sec recharge")
eq(g.LINE("Hello"), None)
print("test-addon-tooltips: ALL OK")
