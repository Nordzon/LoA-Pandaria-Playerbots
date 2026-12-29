r"""Checks ArpgUI's Difficulty panel and skill warnings outside the game (change m57-superunique-health): loads both files in Lua 5.1
against test-guide-addon.py's kind of fake interface. Needs: pip install lupa (in a venv). Run: python arpg/scripts/test-arpgui-panels.py"""
import pathlib, sys
from lupa import lua51

root = pathlib.Path(__file__).resolve().parents[1] / "addons" / "ArpgUI"
lua = lua51.LuaRuntime(unpack_returned_tuples=True)
lua.execute(r'''
UISpecialFrames, SlashCmdList, CHAT, SENT, FILTERS, FRAMES = {}, {}, {}, {}, {}, {}
tinsert = table.insert
STANDARD_TEXT_FONT = "font"
function strsplit(sep, s) local t = {} for p in (s .. sep):gmatch("(.-)%" .. sep) do t[#t + 1] = p end return unpack(t) end
function SendChatMessage(c) SENT[#SENT + 1] = c end
function ChatFrame_AddMessageEventFilter(_, f) FILTERS[#FILTERS + 1] = f end
function UnitLevel() return 40 end
function IsShiftKeyDown() return false end
function GetTime() return 100 end
function PlaySound() end
local M = {}
for _, n in ipairs({ "SetFrameStrata","SetClampedToScreen","SetBackdrop","SetBackdropColor","EnableMouse","SetMovable","RegisterForDrag","StartMoving",
    "StopMovingOrSizing","SetTexture","SetJustifyH","SetWidth","SetTextColor","SetFont","SetShown","LockHighlight","UnlockHighlight","RegisterEvent",
    "SetOwner","AddLine","SetSize" }) do M[n] = function() end end
function M:SetPoint(...) self.p = { ... } end
function M:ClearAllPoints() self.p = nil end
function M:GetPoint() return "TOP", nil, "TOP", 7, -33 end
function M:SetScript(e, f) self.s[e] = f end
function M:SetText(t) self.t = tostring(t) end
function M:Show() self.shown = true if self.s.OnShow then self.s.OnShow(self) end end
function M:Hide() self.shown = false end
function M:IsShown() return self.shown end
function M:Enable() self.on = true end
function M:Disable() self.on = false end
local function New(name) local f = setmetatable({ s = {}, shown = true, on = true }, { __index = M }) FRAMES[#FRAMES + 1] = f if name then _G[name] = f end return f end
function CreateFrame(_, name) return New(name) end
function M:CreateFontString() return New() end
function M:CreateTexture() return New() end
UIParent, Minimap, GameTooltip = New("UIParent"), New(), New()
DEFAULT_CHAT_FRAME = { AddMessage = function(_, m) CHAT[#CHAT + 1] = m end }
function LINE(m) local hidden for _, f in ipairs(FILTERS) do hidden = f(nil, nil, m) or hidden end return hidden end
function HAS(text) for _, f in ipairs(FRAMES) do if f.t and f.t:find(text, 1, true) then return true end end return false end
''')
for f in ("Difficulty.lua", "Mechanics.lua"):
    lua.execute((root / f).read_text(encoding="utf8"))
g, fails = lua.globals(), []
def check(name, ok):
    print(("ok    " if ok else "FAIL  ") + name)
    if not ok: fails.append(name)

old = "ARPGY|0|0|0|0|5|25|15|30|10|5|0|0|5|10|10|1|2|10|10|5|0"      # server before m57
check("old server line: hidden, slider waits", g.LINE(old) and g.HAS("Waiting for the server."))
check("normal", g.LINE(old + "|0|4|25|25|25|3|25|25") and g.HAS("100%") and g.HAS("Up to 200%"))
check("150%", g.LINE(old + "|2|4|25|25|25|3|25|25") and g.HAS("150%") and g.HAS("+50% XP") and g.HAS("50% for 1 more item") and g.HAS("Unique x1.5"))
clicks = lua.eval('''function() for _, f in ipairs(FRAMES) do if f.s.OnClick then f.s.OnClick(f) end end return table.concat(SENT, "\\n") end''')()
check("- and + ask for steps 1 and 3", ".difficulty superunique 1" in clicks and ".difficulty superunique 3" in clicks)
check("200%", g.LINE(old + "|4|4|25|25|25|3|25|25") and g.HAS("200%") and g.HAS("1 more item, better") and g.HAS("Unique x2"))

a = g.ArpgMechanicsAnchor
a.s.OnEvent(a)
check("warnings near the top by default", a.p[1] == "TOP" and a.p[5] == -50 and not a.shown)
g.SlashCmdList.ARPGMECH("move"); check("/arpgmech move shows the box", bool(a.shown))
a.s.OnDragStop(a); g.SlashCmdList.ARPGMECH("move"); a.s.OnEvent(a)
check("dragged place is kept, box gone", a.p[4] == 7 and a.p[5] == -33 and not a.shown)
g.SlashCmdList.ARPGMECH("reset"); check("/arpgmech reset", a.p[5] == -50)
g.LINE("ARPGM|start|0|2500|starburst2|Boss"); check("starburst second wave hint", g.HAS("SWAP"))
g.LINE("ARPGM|start|0|2500|beams2|Boss"); check("crossfire second wave hint", g.HAS("crosswise"))
g.LINE("ARPGM|start|0|2500|grid|Boss"); check("crossfire grid hint", g.HAS("clear square"))
g.LINE("ARPGM|start|0|2000|hook|Boss"); check("hook hint", g.HAS("step out of the lane"))
g.LINE("ARPGM|end|hooked|0"); check("hooked", g.HAS("Hooked!"))
sys.exit(1 if fails else 0)
