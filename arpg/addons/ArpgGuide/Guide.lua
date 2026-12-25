-- ArpgGuide window (change m51-game-guide, owner 2026-12-26: "a small game guide addon that lists the changes we did in a small
-- catalogue that the player can click to learn more"). Left: search box and the catalogue. Right: the page, with buttons that
-- open the matching ArpgUI window and links to related pages. Text lives in Pages.lua. No server traffic.
-- /guide opens it, /guide <word> searches. The "?" button sits by the minimap next to ArpgUI's P, L, T and D.

ArpgGuideDB = ArpgGuideDB or {}

local LIST_W, PAGE_W, ROW_H = 220, 470, 20
local byId, order = {}, {}
for _, p in ipairs(ArpgGuidePages) do
    if p.id then byId[p.id] = p; order[#order + 1] = p end
end
local current, history = nil, {}
local ShowPage

-- ---------------------------------------------------------------- window
local frame = CreateFrame("Frame", "ArpgGuideFrame", UIParent)
frame:SetSize(LIST_W + PAGE_W + 104, 520)
frame:SetPoint("CENTER")
frame:SetFrameStrata("HIGH")
frame:SetToplevel(true)
frame:SetClampedToScreen(true)
frame:SetBackdrop({
    bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background-Dark",
    edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
    tile = true, tileSize = 32, edgeSize = 32,
    insets = { left = 11, right = 12, top = 12, bottom = 11 },
})
frame:EnableMouse(true)
frame:SetMovable(true)
frame:RegisterForDrag("LeftButton")
frame:SetScript("OnDragStart", frame.StartMoving)
frame:SetScript("OnDragStop", frame.StopMovingOrSizing)
frame:Hide()
tinsert(UISpecialFrames, "ArpgGuideFrame")   -- Escape closes it

local close = CreateFrame("Button", nil, frame, "UIPanelCloseButton")
close:SetPoint("TOPRIGHT", -6, -6)
local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -20)
title:SetText("Pandaria ARPG Guide")

local function Scroller(name, x, width)
    local s = CreateFrame("ScrollFrame", name, frame, "UIPanelScrollFrameTemplate")
    s:SetPoint("TOPLEFT", x, -78)
    s:SetPoint("BOTTOMLEFT", x, 24)
    s:SetWidth(width)
    local child = CreateFrame("Frame", nil, s)
    child:SetSize(width, 10)
    s:SetScrollChild(child)
    return s, child
end
local listScroll, list = Scroller("ArpgGuideListScroll", 22, LIST_W)
local pageScroll, page = Scroller("ArpgGuidePageScroll", LIST_W + 58, PAGE_W)

-- ---------------------------------------------------------------- catalogue
local rows = {}
local search = CreateFrame("EditBox", "ArpgGuideSearch", frame, "InputBoxTemplate")
search:SetSize(LIST_W - 50, 20)
search:SetPoint("TOPLEFT", 78, -50)
search:SetAutoFocus(false)
local searchLabel = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
searchLabel:SetPoint("TOPLEFT", 26, -54)
searchLabel:SetText("Search")

-- Every word typed must be somewhere in the page (title or text).
local function Matches(p, words)
    if not p.haystack then p.haystack = string.lower(p.title .. " " .. table.concat(p.body, " ")) end
    for w in string.gmatch(words, "%S+") do
        if not string.find(p.haystack, w, 1, true) then return false end
    end
    return true
end

local function Row(i)
    local b = rows[i]
    if b then return b end
    b = CreateFrame("Button", nil, list)
    b:SetSize(LIST_W, ROW_H)
    b:SetPoint("TOPLEFT", 0, -(i - 1) * ROW_H)
    b:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    b.mark = b:CreateTexture(nil, "BACKGROUND")
    b.mark:SetAllPoints()
    b.mark:SetTexture(1, 0.82, 0, 0.18)
    b.text = b:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    b.text:SetJustifyH("LEFT")
    b:SetScript("OnClick", function(self) if self.id then ShowPage(self.id) end end)
    rows[i] = b
    return b
end

local function RefreshList()
    local words = string.lower(search:GetText() or "")
    local n, cat, first = 0, nil, nil
    for _, p in ipairs(ArpgGuidePages) do
        if p.cat then
            cat = p.cat
        elseif Matches(p, words) then
            if cat then   -- the header only when something under it is shown
                n = n + 1
                local h = Row(n)
                h.id = nil
                h:Disable()
                h.mark:Hide()
                h.text:SetPoint("LEFT", 2, 0)
                h.text:SetText("|cffffd100" .. cat .. "|r")
                h:Show()
                cat = nil
            end
            n = n + 1
            first = first or p.id
            local b = Row(n)
            b.id = p.id
            b:Enable()
            b.text:SetPoint("LEFT", 14, 0)
            b.text:SetText(p.title)
            if p.id == current then b.mark:Show() else b.mark:Hide() end
            b:Show()
        end
    end
    if n == 0 then
        n = 1
        local b = Row(1)
        b.id = nil
        b:Disable()
        b.mark:Hide()
        b.text:SetPoint("LEFT", 2, 0)
        b.text:SetText("|cff999999Nothing found.|r")
        b:Show()
    end
    for i = n + 1, #rows do rows[i]:Hide() end
    list:SetHeight(n * ROW_H)
    return first
end
search:SetScript("OnTextChanged", function()
    RefreshList()
    listScroll:SetVerticalScroll(0)
end)
search:SetScript("OnEnterPressed", function(self)   -- Enter opens the first hit
    local first = RefreshList()
    if first then ShowPage(first) end
    self:ClearFocus()
end)
search:SetScript("OnEscapePressed", function(self) self:SetText(""); self:ClearFocus() end)

-- ---------------------------------------------------------------- page
local head = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
head:SetPoint("TOPLEFT", LIST_W + 60, -52)
local back = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
back:SetSize(60, 22)
back:SetPoint("TOPRIGHT", -44, -48)
back:SetText("Back")

local lines, bullets, buttons = {}, {}, {}
local function Line(i)
    if not lines[i] then
        lines[i] = page:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
        lines[i]:SetJustifyH("LEFT")
        lines[i]:SetSpacing(2)
        bullets[i] = page:CreateFontString(nil, "OVERLAY", "GameFontNormal")
        bullets[i]:SetText("-")
    end
    return lines[i], bullets[i]
end
local function PageButton(i)
    if not buttons[i] then buttons[i] = CreateFrame("Button", nil, page, "UIPanelButtonTemplate") end
    return buttons[i]
end

local function Layout()
    local p = byId[current]
    if not p then return end
    head:SetText(p.title)
    local y, used = 0, 0
    for i, text in ipairs(p.body) do
        local kind = string.sub(text, 1, 2)
        local fs, dot = Line(i)
        local indent = 0
        dot:Hide()
        fs:ClearAllPoints()
        if kind == "# " then
            fs:SetFontObject(GameFontNormal)
            text = string.sub(text, 3)
            y = y + 8
        else
            fs:SetFontObject(GameFontHighlight)
            if kind == "- " then
                text = string.sub(text, 3)
                indent = 14
                dot:ClearAllPoints()
                dot:SetPoint("TOPLEFT", 3, -y)
                dot:Show()
            end
        end
        fs:SetWidth(PAGE_W - 10 - indent)
        fs:SetPoint("TOPLEFT", indent, -y)
        fs:SetText(text)
        fs:Show()
        y = y + fs:GetStringHeight() + 6
        used = i
    end
    for i = used + 1, #lines do lines[i]:Hide(); bullets[i]:Hide() end

    -- Buttons: gold label row "Open" (windows of ArpgUI), then the related pages; they wrap inside the page.
    local n, x = 0, 0
    y = y + 10
    local function Add(text, click)
        n = n + 1
        local b = PageButton(n)
        b:SetText(text)
        local w = math.max(80, b:GetTextWidth() + 24)
        if x > 0 and x + w > PAGE_W - 10 then x = 0; y = y + 26 end
        b:SetSize(w, 22)
        b:ClearAllPoints()
        b:SetPoint("TOPLEFT", x, -y)
        b:SetScript("OnClick", click)
        b:Show()
        x = x + w + 6
    end
    for _, o in ipairs(p.open or {}) do
        local fn = SlashCmdList[o[2]]
        if fn then Add("Open: " .. o[1], function() fn("") end) end
    end
    if x > 0 then x = 0; y = y + 32 end
    for _, id in ipairs(p.see or {}) do
        Add(byId[id].title, function() ShowPage(id) end)
    end
    if n > 0 then y = y + 28 end
    for i = n + 1, #buttons do buttons[i]:Hide() end
    page:SetHeight(y + 10)
end

function ShowPage(id, isBack)
    if not byId[id] then return end
    if current and current ~= id and not isBack then history[#history + 1] = current end
    current = id
    ArpgGuideDB.page = id
    ArpgGuideDB.seen = true
    Layout()
    pageScroll:SetVerticalScroll(0)
    RefreshList()
    if #history > 0 then back:Enable() else back:Disable() end
end
back:SetScript("OnClick", function()
    local id = table.remove(history)
    if id then ShowPage(id, true) end
end)

-- Text heights are only right once the window is on screen (and after /fonts changes): lay out at every opening.
frame:SetScript("OnShow", function() ShowPage(current or ArpgGuideDB.page or "start", true) end)

local function Toggle()
    if frame:IsShown() then frame:Hide() else frame:Show() end
end

SLASH_ARPGGUIDE1 = "/guide"
SLASH_ARPGGUIDE2 = "/arpgguide"
SlashCmdList["ARPGGUIDE"] = function(msg)
    msg = strtrim(msg or "")
    if msg == "" then Toggle() return end
    frame:Show()
    search:SetText(msg)
    local first = RefreshList()
    if first then ShowPage(first) end
end

-- ---------------------------------------------------------------- "?" button by the minimap + one hint per character
local launcher = CreateFrame("Button", "ArpgGuideLauncher", UIParent, "UIPanelButtonTemplate")
launcher:SetSize(26, 26)
launcher:SetText("?")
launcher:SetMovable(true)
launcher:RegisterForDrag("LeftButton")
launcher:SetScript("OnDragStart", launcher.StartMoving)
launcher:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    local point, _, rel, x, y = self:GetPoint()
    ArpgGuideDB.launcher = { point, rel, x, y }
end)
launcher:SetScript("OnClick", Toggle)
launcher:SetScript("OnEnter", function(self)
    GameTooltip:SetOwner(self, "ANCHOR_LEFT")
    GameTooltip:SetText("Game guide")
    GameTooltip:AddLine("What is different here, and tips to get started.", 1, 1, 1, true)
    GameTooltip:Show()
end)
launcher:SetScript("OnLeave", function() GameTooltip:Hide() end)

local boot = CreateFrame("Frame")
boot:RegisterEvent("PLAYER_LOGIN")
boot:SetScript("OnEvent", function()
    local s = ArpgGuideDB.launcher
    launcher:ClearAllPoints()
    if s then
        launcher:SetPoint(s[1], UIParent, s[2], s[3], s[4])
    else
        launcher:SetPoint("TOPRIGHT", Minimap, "BOTTOMLEFT", 116, 4)   -- right of the difficulty "D"
    end
    if not ArpgGuideDB.seen then
        DEFAULT_CHAT_FRAME:AddMessage("|cff66ccffPandaria ARPG:|r new here? Click the |cffffd100?|r button by the minimap or type |cffffd100/guide|r.")
    end
end)
