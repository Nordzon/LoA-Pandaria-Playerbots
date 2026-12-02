-- Quest arrow (change m10-quest-arrow, owner 2026-12-02): a yellow arrow, separate from TomTom's (that one stays for the
-- Unique alerts), pointing to the FOCUSED quest = the one clicked in the objectives tracker (the client's "super-tracked"
-- quest). Target = the quest's map marker (QuestPOIGetIconInfo): the objective area while objectives are open, the hand-in
-- point once complete (the client moves the marker itself). No focus-changed event exists in 5.4.8: we poll it.
-- Needs TomTom: its Astrolabe library gives cross-zone distances and the minimap pin; its arrow image is reused, tinted yellow.
-- Options (account-wide, ArpgUIAccountDB.questArrow): panel "ArpgUI Quest Arrow" or /arpgquest; /arpgquest reset = position.

local DEFAULTS = { enabled = true, minimap = true, hideInCombat = false, lock = false, arrival = 10 }
local YELLOW = { 1, 0.82, 0 }
local TWO_PI = math.pi * 2
local ARROW_TEX = "Interface\\AddOns\\TomTom\\Images\\Arrow"
local HERE_TEX = "Interface\\AddOns\\TomTom\\Images\\Arrow-UP"

local function DB()
    ArpgUIAccountDB = ArpgUIAccountDB or {}
    ArpgUIAccountDB.questArrow = ArpgUIAccountDB.questArrow or {}
    return ArpgUIAccountDB.questArrow
end
local function Opt(key)
    local o = DB()
    if o[key] == nil then o[key] = DEFAULTS[key] end
    return o[key]
end
local function SetOpt(key, v) DB()[key] = v end

local astro
local function Astro()
    if not astro and DongleStub then
        local ok, lib = pcall(DongleStub, "Astrolabe-1.0")
        if ok then astro = lib end
    end
    return astro
end

-- ---------------------------------------------------------------- arrow frame
local arrow = CreateFrame("Button", "ArpgQuestArrow", UIParent)
arrow:SetSize(56, 42)
arrow:SetPoint("CENTER", UIParent, "CENTER", 0, 160)
arrow:SetMovable(true)
arrow:SetClampedToScreen(true)
arrow:EnableMouse(true)
arrow:RegisterForDrag("LeftButton")
arrow:Hide()
local tex = arrow:CreateTexture(nil, "OVERLAY")
tex:SetAllPoints()
tex:SetTexture(ARROW_TEX)
tex:SetVertexColor(unpack(YELLOW))
local titleText = arrow:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
titleText:SetPoint("TOP", arrow, "BOTTOM", 0, 0)
local distText = arrow:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
distText:SetPoint("TOP", titleText, "BOTTOM", 0, 0)

local function SavePos()
    local point, _, relPoint, x, y = arrow:GetPoint(1)
    DB().pos = { point, relPoint, x, y }
end
local function RestorePos()
    local p = DB().pos
    arrow:ClearAllPoints()
    if p then arrow:SetPoint(p[1], UIParent, p[2], p[3], p[4])
    else arrow:SetPoint("CENTER", UIParent, "CENTER", 0, 160) end
end
arrow:SetScript("OnDragStart", function(self) if not Opt("lock") then self:StartMoving() end end)
arrow:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    self:SetUserPlaced(false)   -- we keep the position ourselves (account-wide), not the client's per-character layout file
    SavePos()
end)

-- ---------------------------------------------------------------- minimap pin
local pin = CreateFrame("Button", "ArpgQuestArrowPin", Minimap)
pin:SetSize(14, 14)
pin:SetFrameLevel(Minimap:GetFrameLevel() + 5)
local pinTex = pin:CreateTexture(nil, "OVERLAY")
pinTex:SetAllPoints()
pinTex:SetTexture("Interface\\TargetingFrame\\UI-RaidTargetingIcon_1")   -- yellow star
pin:Hide()
local pinPlaced = false

-- ---------------------------------------------------------------- target
local target            -- { qid, m, f, x, y, title }
local lastNoMarker      -- quest id we already told "no map marker" about
local function RemovePin()
    if pinPlaced and Astro() then pcall(astro.RemoveIconFromMinimap, astro, pin) end
    pinPlaced = false
    pin:Hide()
end
local function PlacePin()
    RemovePin()
    if target and Opt("enabled") and Opt("minimap") and Astro() then
        local ok = pcall(astro.PlaceIconOnMinimap, astro, pin, target.m, target.f, target.x, target.y)
        pinPlaced = ok
    end
end
pin:SetScript("OnEnter", function(self)
    if not target then return end
    GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
    GameTooltip:SetText(target.title, unpack(YELLOW))
    GameTooltip:Show()
end)
pin:SetScript("OnLeave", function() GameTooltip:Hide() end)

local function UpdateVisibility()
    local show = target and Opt("enabled") and Astro()
        and not (Opt("hideInCombat") and UnitAffectingCombat("player"))
    if show then arrow:Show() else arrow:Hide() end
end

local function SetTarget(t)
    local same = target and t and target.qid == t.qid and target.m == t.m and target.f == t.f
        and target.x == t.x and target.y == t.y and target.title == t.title
    if same then return end
    target = t
    if t then titleText:SetText(t.title) end
    PlacePin()
    UpdateVisibility()
end

-- The marker position comes for the map the client has selected: call with the right map selected.
local function MarkerOnSelectedMap(qid)
    QuestMapUpdateAllQuests()
    QuestPOIUpdateIcons()
    local completed, x, y = QuestPOIGetIconInfo(qid)
    if x and y and (x > 0 or y > 0) then return completed, x, y end
end

local busy = false
local function Refresh()
    if busy then return end
    local qid = GetSuperTrackedQuestID and GetSuperTrackedQuestID() or 0
    if not Opt("enabled") or not Astro() or not qid or qid == 0 then SetTarget(nil) return end
    -- Never change the map the player is looking at: keep the last target until the world map closes.
    if WorldMapFrame and WorldMapFrame:IsShown() then return end
    local idx = GetQuestLogIndexByID(qid)
    if not idx or idx == 0 then SetTarget(nil) return end
    local title = GetQuestLogTitle(idx)
    busy = true
    local cvar = GetCVar("questPOI")
    SetCVar("questPOI", 1)   -- the marker data needs it (TomTom does the same)
    SetMapToCurrentZone()
    local m, f = GetCurrentMapAreaID(), GetCurrentMapDungeonLevel()
    local completed, x, y = MarkerOnSelectedMap(qid)
    if not x then
        -- The quest's marker is on another map (next zone, a sub-zone map): look there, then back.
        local ok, qm, qf = pcall(GetQuestWorldMapAreaID, qid)
        if ok and qm and qm > 0 and qm ~= m then
            SetMapByID(qm)
            if qf and qf > 0 then SetDungeonLevel(qf) end
            m, f = GetCurrentMapAreaID(), GetCurrentMapDungeonLevel()
            completed, x, y = MarkerOnSelectedMap(qid)
            SetMapToCurrentZone()
        end
    end
    SetCVar("questPOI", cvar or 0)
    busy = false
    if not x then
        if lastNoMarker ~= qid then
            lastNoMarker = qid
            DEFAULT_CHAT_FRAME:AddMessage("|cffffd100ArpgUI quest arrow:|r '" .. (title or qid) .. "' has no map marker.")
        end
        SetTarget(nil)
        return
    end
    SetTarget({ qid = qid, m = m, f = f, x = x, y = y, title = completed and ("Turn in: " .. title) or title })
end

-- ---------------------------------------------------------------- per-frame update
local showingHere = false
local function ShowHere(here)
    if here == showingHere then return end
    showingHere = here
    if here then
        tex:SetTexture(HERE_TEX)
        tex:SetTexCoord(0, 53 / 512, 0, 70 / 512)
        arrow:SetSize(42, 56)
    else
        tex:SetTexture(ARROW_TEX)
        arrow:SetSize(56, 42)
    end
    tex:SetVertexColor(unpack(YELLOW))
end

local dirty, sinceRefresh, sinceDraw, lastFocus = true, 0, 0, nil
arrow:SetScript("OnUpdate", function(self, elapsed)
    sinceDraw = sinceDraw + elapsed
    if sinceDraw < 0.03 or not target then return end
    sinceDraw = 0
    local pm, pf, px, py = astro:GetUnitPosition("player", true)   -- as TomTom: never changes the selected map
    local dist, xd, yd
    if pm then dist, xd, yd = astro:ComputeDistance(pm, pf, px, py, target.m, target.f, target.x, target.y) end
    if not dist then   -- other continent / no position (instance): no direction to show
        tex:Hide()
        distText:SetText("far away")
        return
    end
    tex:Show()
    distText:SetFormattedText("%d yd", dist)
    if dist <= Opt("arrival") then
        ShowHere(true)
        distText:SetText("here")
        return
    end
    ShowHere(false)
    local dir = math.atan2(xd, -yd)   -- same convention as Astrolabe:GetDirectionToIcon
    if dir > 0 then dir = TWO_PI - dir else dir = -dir end
    local angle = dir - GetPlayerFacing()
    local cell = math.floor(angle / TWO_PI * 108 + 0.5) % 108   -- TomTom's arrow sheet: 108 frames, 9 x 12, 56 x 42 px
    local col, row = cell % 9, math.floor(cell / 9)
    tex:SetTexCoord(col * 56 / 512, (col + 1) * 56 / 512, row * 42 / 512, (row + 1) * 42 / 512)
end)

-- Refresh driver: runs even while the arrow is hidden (it decides whether to show it).
local driver = CreateFrame("Frame")
driver:SetScript("OnUpdate", function(self, elapsed)
    sinceRefresh = sinceRefresh + elapsed
    if sinceRefresh < 0.5 then return end
    local focus = GetSuperTrackedQuestID and GetSuperTrackedQuestID() or 0
    -- Re-read on events, on focus change, and every 5 s as a safety net.
    if dirty or focus ~= lastFocus or sinceRefresh >= 5 then
        dirty, lastFocus, sinceRefresh = false, focus, 0
        Refresh()
    end
end)
driver:RegisterEvent("PLAYER_LOGIN")
driver:RegisterEvent("PLAYER_ENTERING_WORLD")
driver:RegisterEvent("QUEST_POI_UPDATE")
driver:RegisterEvent("QUEST_LOG_UPDATE")
driver:RegisterEvent("ZONE_CHANGED")
driver:RegisterEvent("ZONE_CHANGED_NEW_AREA")
driver:RegisterEvent("PLAYER_REGEN_DISABLED")
driver:RegisterEvent("PLAYER_REGEN_ENABLED")
driver:SetScript("OnEvent", function(self, event)
    if event == "PLAYER_LOGIN" then
        RestorePos()
        if not Astro() then
            DEFAULT_CHAT_FRAME:AddMessage("|cffffd100ArpgUI quest arrow:|r needs the TomTom add-on (off).")
        end
    elseif event == "PLAYER_REGEN_DISABLED" or event == "PLAYER_REGEN_ENABLED" then
        UpdateVisibility()
        return
    end
    dirty = true
end)
if WorldMapFrame then WorldMapFrame:HookScript("OnHide", function() dirty = true end) end

-- ---------------------------------------------------------------- options panel
local options = CreateFrame("Frame", "ArpgQuestArrowOptions", UIParent)
options:Hide()
options.name = "ArpgUI Quest Arrow"
local head = options:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
head:SetPoint("TOPLEFT", 16, -16)
head:SetText("ArpgUI Quest Arrow")
local sub = options:CreateFontString(nil, "ARTWORK", "GameFontHighlightSmall")
sub:SetPoint("TOPLEFT", head, "BOTTOMLEFT", 0, -6)
sub:SetWidth(560)
sub:SetJustifyH("LEFT")
sub:SetText("A yellow arrow to the focused quest (click a quest in the objectives tracker). Drag the arrow to move it. Needs TomTom.")

local checks = {}
local function Check(key, label, y, after)
    local c = CreateFrame("CheckButton", "ArpgQuestArrowOpt_" .. key, options, "InterfaceOptionsCheckButtonTemplate")
    c:SetPoint("TOPLEFT", options, "TOPLEFT", 20, y)
    _G[c:GetName() .. "Text"]:SetText(label)
    c:SetScript("OnClick", function(self)
        SetOpt(key, self:GetChecked() and true or false)
        if after then after() end
    end)
    checks[key] = c
end
Check("enabled", "Show the quest arrow", -70, function() dirty = true Refresh() PlacePin() UpdateVisibility() end)
Check("minimap", "Show a minimap pin at the quest target", -98, PlacePin)
Check("hideInCombat", "Hide the arrow in combat", -126, UpdateVisibility)
Check("lock", "Lock the arrow (no dragging)", -154)

local sl = CreateFrame("Slider", "ArpgQuestArrowOpt_arrival", options, "OptionsSliderTemplate")
sl:SetWidth(260)
sl:SetPoint("TOPLEFT", options, "TOPLEFT", 24, -200)
sl:SetMinMaxValues(3, 50)
sl:SetValueStep(1)
_G[sl:GetName() .. "Low"]:SetText(3)
_G[sl:GetName() .. "High"]:SetText(50)
local function SlLabel(v) _G[sl:GetName() .. "Text"]:SetText(string.format("Show 'here' within: %d yd", v)) end
sl:SetScript("OnValueChanged", function(self, v)
    v = math.floor(v + 0.5)
    SlLabel(v)
    SetOpt("arrival", v)
end)

local reset = CreateFrame("Button", nil, options, "UIPanelButtonTemplate")
reset:SetSize(170, 22)
reset:SetPoint("TOPLEFT", options, "TOPLEFT", 20, -246)
reset:SetText("Reset arrow position")
reset:SetScript("OnClick", function() DB().pos = nil RestorePos() end)

options:SetScript("OnShow", function()
    for key, c in pairs(checks) do c:SetChecked(Opt(key)) end
    sl:SetValue(Opt("arrival"))
    SlLabel(Opt("arrival"))
end)
InterfaceOptions_AddCategory(options)

SLASH_ARPGQUEST1 = "/arpgquest"
SlashCmdList["ARPGQUEST"] = function(msg)
    msg = string.lower(msg or "")
    if msg == "reset" then
        DB().pos = nil
        RestorePos()
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI quest arrow: position reset")
    else
        InterfaceOptionsFrame_OpenToCategory(options)
        InterfaceOptionsFrame_OpenToCategory(options)
    end
end
