r"""Checks the ArpgGuide addon outside the game (change m51-game-guide): loads it in Lua 5.1 (package lupa) against a small fake of
the game's interface, opens every page, clicks every button, searches. Needs: pip install lupa (in a venv).
Run: python arpg/scripts/test-guide-addon.py"""
import pathlib, re, sys
from lupa import lua51

root = pathlib.Path(__file__).resolve().parents[1] / "addons"
lua = lua51.LuaRuntime(unpack_returned_tuples=True)
lua.execute(r'''
UISpecialFrames, SlashCmdList, CHAT = {}, {}, {}
tinsert = table.insert
function strtrim(s) return (s:gsub("^%s+", ""):gsub("%s+$", "")) end
local M = {}
-- Unknown methods are an error, so only calls that exist in the 5.4.8 client belong in this list.
for _, n in ipairs({ "SetPoint","ClearAllPoints","SetFrameStrata","SetToplevel","SetClampedToScreen","SetBackdrop","EnableMouse","SetMovable",
    "RegisterForDrag","StartMoving","StopMovingOrSizing","SetAllPoints","SetTexture","SetJustifyH","SetSpacing","SetFontObject","SetWidth",
    "SetScrollChild","SetVerticalScroll","SetAutoFocus","ClearFocus","SetHighlightTexture","RegisterEvent","SetOwner","AddLine" }) do
    M[n] = function() end
end
function M:SetSize(w, h) assert(w > 0 and h > 0) self.w, self.h = w, h end
function M:SetHeight(h) assert(h > 0) self.h = h end
function M:SetScript(e, f) self.s[e] = f end
function M:SetText(t) assert(type(t) == "string") self.t = t if self.s.OnTextChanged then self.s.OnTextChanged(self) end end
function M:GetText() return self.t or "" end
function M:GetTextWidth() return #(self.t or "") * 7 end
function M:GetStringHeight() return 14 * math.ceil(#(self.t or "") / 70) end
function M:Show() local was = self.shown self.shown = true if not was and self.s.OnShow then self.s.OnShow(self) end end
function M:Hide() self.shown = false end
function M:IsShown() return self.shown end
function M:Enable() self.on = true end
function M:Disable() self.on = false end
function M:GetPoint() return "CENTER", nil, "CENTER", 1, 2 end
FRAMES = {}
local function New(name) local f = setmetatable({ s = {}, shown = true, on = true }, { __index = M }) FRAMES[#FRAMES + 1] = f if name then _G[name] = f end return f end
function CreateFrame(_, name) return New(name) end
function M:CreateFontString() return New() end
function M:CreateTexture() return New() end
UIParent, Minimap, GameTooltip, GameFontNormal, GameFontHighlight = New(), New(), New(), {}, {}
DEFAULT_CHAT_FRAME = { AddMessage = function(_, m) CHAT[#CHAT + 1] = m end }
''')
fails = []
def check(name, ok):
    print(("ok    " if ok else "FAIL  ") + name)
    if not ok: fails.append(name)

ui = "\n".join(f.read_text(encoding="utf8") for f in (root / "ArpgUI").glob("*.lua"))
keys = set(re.findall(r'SlashCmdList\["(\w+)"\]', ui))
lua.globals().OPENED = lua.table()
for k in keys: lua.execute(f'SlashCmdList["{k}"] = function(m) OPENED["{k}"] = true end')
for f in [l.strip() for l in (root / "ArpgGuide/ArpgGuide.toc").read_text().splitlines() if l.strip() and not l.startswith("#")]:
    lua.execute((root / "ArpgGuide" / f).read_text(encoding="utf8"))
g = lua.globals()
pages = [p for p in g.ArpgGuidePages.values() if p.id]
ids = [p.id for p in pages]
check(f"{len(ids)} pages, ids unique", len(ids) == len(set(ids)))
check("links lead to pages", all(s in ids for p in pages for s in (p.see.values() if p.see else [])))
check("window buttons exist in ArpgUI", all(o[2] in keys for p in pages for o in (p.open.values() if p.open else [])))
text = (root / "ArpgGuide/Pages.lua").read_text(encoding="utf8")
check("plain ASCII, no pipe characters in the text", text.isascii() and "|" not in text)
slashes = set(re.findall(r'SLASH_\w+ = "(/\w+)"', "\n".join(f.read_text(encoding="utf8") for f in root.glob("*/*.lua"))))
used = set(re.findall(r"(?<![\w/])/[a-z]{3,}", text))
check(f"every command in the text exists {sorted(used - slashes)}", used <= slashes)
g.FRAMES[1]  # window
boot = [f for f in g.FRAMES.values() if f.s.OnEvent][0]
boot.s.OnEvent(boot)
check("first login: one chat hint", len(g.CHAT) == 1)
g.SlashCmdList["ARPGGUIDE"]("")
check("/guide opens the first page", g.ArpgGuideFrame.shown and g.ArpgGuideDB.page == "start")
clicked = 0
for pid in ids:
    title = next(p.title for p in pages if p.id == pid)
    row = [f for f in g.FRAMES.values() if f.id == pid and f.shown][0]
    row.s.OnClick(row)
    assert g.ArpgGuideDB.page == pid, pid
    for b in [f for f in g.FRAMES.values() if f.shown and f.t and f.t.startswith("Open: ") and f.s.OnClick]:
        b.s.OnClick(b); clicked += 1
check(f"every page opens from the catalogue, {clicked} window buttons work", clicked == sum(len(p.open) for p in pages if p.open))
back = [f for f in g.FRAMES.values() if f.t == "Back"][0]
back.s.OnClick(back)
check("Back returns to the page before", g.ArpgGuideDB.page == ids[-2])
g.SlashCmdList["ARPGGUIDE"]("riftwalker sigil")
shown = [f.id for f in g.FRAMES.values() if f.id and f.shown]
check(f"search finds {shown}", "rifts" in shown and len(shown) < 6)
g.SlashCmdList["ARPGGUIDE"]("zzzz")
check("search without a hit says so", any(f.shown and f.t and "Nothing found" in f.t for f in g.FRAMES.values()))
boot.s.OnEvent(boot)
check("no hint once opened", len(g.CHAT) == 1)
sys.exit(1 if fails else 0)
