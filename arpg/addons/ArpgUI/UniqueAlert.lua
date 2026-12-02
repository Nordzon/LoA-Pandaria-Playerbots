-- Unique alert (change m10-unique-alert, owner 2026-11-29): replaces _NPCScan. _NPCScan finds each monster only once (it
-- watches the client's creature cache, which add-ons cannot clear). The server knows where its Superuniques, Treasure
-- Goblins, Champions and the classic Blizzard rares are, and sends a hidden line when one comes near
-- (Arpg.Superunique.AlertRange):
--   ARPGU|<kind>|<name>|<map x>|<map y>|<yards>|<area>|<creature id>     kind = superunique / goblin / rare / champion
-- Per kind (options panel "ArpgUI Alerts", /arpgalert): "Queue" = a row in the queue at the bottom right, "Alert" = raid-warning
-- banner + sound + chat line + TomTom arrow. Defaults: all on, Champions queue only.
-- Queue: rolling, up to "Lines" rows (1-20). Owner 2026-12-02, in the options panel: newest at the top or at the bottom, Size
-- (scales text and box together), Lines, and "Unlock to move" (drag the title line; position kept per character). Click a row to target the monster; its small x removes it and ignores that
-- monster until you log out (by creature id; its respawn too). The server follows each announced monster: dead / gone /
-- farther than the leave distance -> "ARPGX|<kind>|<id>" and the row goes; coming back within the alert distance announces
-- it again. Both distances are in the options (sent with ".alertrange set <alert> <leave>", answer "ARPGA|alert|leave").
-- The rows are secure buttons, which the game lets add-ons change only out of combat: an alert in combat shows the banner at
-- once and joins the queue when the fight ends.
-- /arpgalert           options panel
-- /arpgalert clear     empty the queue
-- /arpgalert forget    stop ignoring the monsters you dismissed
-- /arpgalert reset     put the queue box back at the bottom right

local ROW_CAP = 20   -- most rows the "Lines" option allows
local KINDS = { "superunique", "goblin", "rare", "champion" }
local KIND = {
    superunique = { color = "|cffff8000", label = "Unique",   queue = true, alert = true },
    goblin      = { color = "|cffffd200", label = "Goblin",   queue = true, alert = true },
    rare        = { color = "|cff4fc3f7", label = "Rare",     queue = true, alert = true },
    champion    = { color = "|cff40c040", label = "Champion", queue = true, alert = false },
}
local GLOBAL_DEFAULTS = { sound = true, tomtom = true, alertRange = 100, leaveRange = 350,
    newestOnTop = false, scale = 1.0, maxRows = 10, lock = true }   -- newestOnTop false = newest next to the title line
local ignored = {}   -- dismissed with the x: until logout

local function DB()
    ArpgUIDB = ArpgUIDB or {}
    ArpgUIDB.uniqueAlert = ArpgUIDB.uniqueAlert or {}
    local o = ArpgUIDB.uniqueAlert
    return o
end
local function Opt(key)
    local o = DB()
    if o[key] == nil then
        local kind, what = string.match(key, "^(%a+)_(%a+)$")
        if kind and KIND[kind] then o[key] = KIND[kind][what] else o[key] = GLOBAL_DEFAULTS[key] end
    end
    return o[key]
end
local function SetOpt(key, v) Opt(key) DB()[key] = v end

-- ---------------------------------------------------------------- queue
local panel = CreateFrame("Frame", "ArpgUniqueQueue", UIParent)
panel:SetSize(280, 16)
panel:SetPoint("BOTTOMRIGHT", UIParent, "BOTTOMRIGHT", -40, 260)
panel:SetMovable(true)
panel:SetClampedToScreen(true)
local title = panel:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
title:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 2, 0)
panel:Hide()

-- Position: kept in UIParent units (offset x scale), so changing Size does not move the box.
local function SavePos()
    local point, _, relPoint, x, y = panel:GetPoint(1)
    local sc = panel:GetScale()
    DB().pos = { point, relPoint, x * sc, y * sc }
end
local function RestorePos()
    local p, sc = DB().pos, panel:GetScale()
    panel:ClearAllPoints()
    if p then panel:SetPoint(p[1], UIParent, p[2], p[3] / sc, p[4] / sc)
    else panel:SetPoint("BOTTOMRIGHT", UIParent, "BOTTOMRIGHT", -40 / sc, 260 / sc) end
end
-- Drag handle: the title line (the rows are click-to-target buttons). Only out of combat: the rows are secure frames.
local handle = CreateFrame("Frame", nil, panel)
handle:SetAllPoints(panel)
handle:EnableMouse(true)
handle:RegisterForDrag("LeftButton")
handle:SetScript("OnDragStart", function()
    if not Opt("lock") and not InCombatLockdown() then panel:StartMoving() end
end)
handle:SetScript("OnDragStop", function()
    panel:StopMovingOrSizing()
    panel:SetUserPlaced(false)   -- we keep the position ourselves
    SavePos()
end)

local entries, pending = {}, false   -- newest first: { kind, name, x, y, area, id }
local Layout

-- TomTom arrows per monster id: removed when the monster dies / despawns / is out of range (ARPGX) or is dismissed
-- (owner 2026-11-29: "tomtom arrows are not clearing after killing a unique").
local arrows = {}
local function RemoveTomTom(id)
    local uid = id and arrows[id]
    if not uid then return end
    arrows[id] = nil
    if TomTom and TomTom.RemoveWaypoint then pcall(TomTom.RemoveWaypoint, TomTom, uid) end
end

local function Dismiss(e)
    if not e then return end
    RemoveTomTom(e.id)
    if e.id and e.id ~= "" then ignored[e.id] = true end
    for j, x in ipairs(entries) do
        if x == e then table.remove(entries, j) break end
    end
    Layout()
end

local rows = {}
for i = 1, ROW_CAP do
    local b = CreateFrame("Button", "ArpgUniqueQueueRow" .. i, panel, "SecureActionButtonTemplate,UIPanelButtonTemplate")
    b:SetSize(258, 20)
    b:SetPoint("BOTTOMLEFT", panel, "TOPLEFT", 0, (i - 1) * 22)
    b:RegisterForClicks("LeftButtonUp")
    b:SetAttribute("type", "macro")
    local fs = b:GetFontString()
    if fs then fs:ClearAllPoints() fs:SetPoint("LEFT", b, "LEFT", 6, 0) fs:SetPoint("RIGHT", b, "RIGHT", -4, 0) fs:SetJustifyH("LEFT") end
    b:Hide()
    -- The x is a plain button beside the row (not part of the secure one), so it also works in combat.
    local x = CreateFrame("Button", nil, panel, "UIPanelCloseButton")
    x:SetSize(22, 22)
    x:SetPoint("LEFT", b, "RIGHT", 0, 0)
    x:SetScript("OnClick", function()
        local e = b.entry
        if not e then return end
        if InCombatLockdown() then
            e.dismissed = true
            b:SetText("|cff808080" .. e.name .. " (dismissed)|r")
            x:Hide()
            RemoveTomTom(e.id)
            ignored[e.id or ""] = true
            pending = true
        else
            Dismiss(e)
        end
    end)
    x:Hide()
    b.close = x
    rows[i] = b
end

Layout = function()
    if InCombatLockdown() then
        pending = true
        return
    end
    pending = false
    panel:SetScale(Opt("scale"))
    RestorePos()
    handle:EnableMouse(not Opt("lock"))
    title:SetText(Opt("lock") and "Nearby (click: target, x: dismiss)" or "Nearby - drag this line to move (lock it in /arpgalert)")
    for i = #entries, 1, -1 do
        if entries[i].dismissed then table.remove(entries, i) end
    end
    while #entries > Opt("maxRows") do table.remove(entries) end
    -- entries[1] is the newest; rows count upward from the title line (row 1 is the lowest).
    local n = #entries
    for i = 1, ROW_CAP do
        local e, b = nil, rows[i]
        if i <= n then e = entries[Opt("newestOnTop") and (n - i + 1) or i] end
        if e then
            local k = KIND[e.kind] or KIND.rare
            b:SetAttribute("macrotext", "/targetexact " .. e.name)
            b:SetText(string.format("%s%s|r %s |cffaaaaaa(%.0f, %.0f)|r", k.color, k.label, e.name, e.x, e.y))
            b.entry = e
            b:Show()
            b.close:Show()
        else
            b.entry = nil
            b:Hide()
            b.close:Hide()
        end
    end
    if entries[1] or not Opt("lock") then panel:Show() else panel:Hide() end
end

local events = CreateFrame("Frame")
events:RegisterEvent("PLAYER_REGEN_ENABLED")
events:SetScript("OnEvent", function() if pending then Layout() end end)

local function AddTomTom(id, name, x, y, zone)
    if not Opt("tomtom") or not TomTom or not TomTom.AddMFWaypoint then return end
    RemoveTomTom(id)   -- a respawn: one arrow per monster
    -- x/y are on the MONSTER's zone map (the server sends its zone): a monster across a zone border is not on the player's
    -- map (owner 2026-11-29: arrow 1600 yd off). MapAreas.lua (generated) maps zone -> world map area.
    local mapId, floor = ArpgMapAreaByZone and zone and ArpgMapAreaByZone[zone], 0
    if not mapId then
        SetMapToCurrentZone()
        mapId, floor = GetCurrentMapAreaID(), GetCurrentMapDungeonLevel()
    end
    -- TomTom v50400: AddMFWaypoint(map, floor, x, y, opts), x/y 0-1 (AddWaypoint is the old (x, y, desc) form)
    local ok, uid = pcall(TomTom.AddMFWaypoint, TomTom, mapId, floor, x / 100, y / 100,
        { title = name, persistent = false, minimap = true, world = true, cleardistance = 15 })
    if ok and uid then arrows[id] = uid end
end

local function SendRanges()
    SendChatMessage(string.format(".alertrange set %d %d", Opt("alertRange"), Opt("leaveRange")), "SAY")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    local tag = string.sub(msg, 1, 6)
    if tag == "ARPGA|" then return true end   -- the server's answer to .alertrange
    if tag == "ARPGX|" then
        -- Dead, gone or farther than the leave distance: the row goes (it comes back with a new ARPGU).
        local _, kind, id = strsplit("|", msg)
        id = (kind or "") .. ":" .. (id or "")
        RemoveTomTom(id)
        if InCombatLockdown() then
            -- Secure rows can't move or hide in combat: grey it out now, it goes when the fight ends.
            for _, b in ipairs(rows) do
                local e = b.entry
                if e and e.id == id and not e.dismissed then
                    e.dismissed = true
                    b:SetText("|cff808080" .. e.name .. " (gone)|r")
                    b.close:Hide()
                end
            end
            pending = true
        else
            for i = #entries, 1, -1 do
                if entries[i].id == id then table.remove(entries, i) end
            end
            Layout()
        end
        return true
    end
    if tag ~= "ARPGU|" then return false end
    local _, kind, name, x, y, dist, area, id, zone = strsplit("|", msg)
    zone = tonumber(zone)
    x, y, dist = tonumber(x) or 0, tonumber(y) or 0, tonumber(dist) or 0
    id = (id and id ~= "") and (kind .. ":" .. id) or (kind .. ":" .. name)
    local k = KIND[kind] or KIND.rare
    if ignored[id] then return true end
    if Opt(kind .. "_alert") then
        RaidNotice_AddMessage(RaidWarningFrame, string.format("%s%s|r nearby!", k.color, name), ChatTypeInfo["RAID_WARNING"])
        if Opt("sound") then PlaySound("RaidWarning") end
        DEFAULT_CHAT_FRAME:AddMessage(string.format("%s[%s]|r %s - %s (%.1f, %.1f), %d yd", k.color, k.label, name,
            (area and area ~= "") and area or GetZoneText(), x, y, dist))
        AddTomTom(id, name, x, y, zone)
    end
    if Opt(kind .. "_queue") then
        for i = #entries, 1, -1 do   -- the same monster again (a respawn): move it to the top
            if entries[i].id == id then table.remove(entries, i) end
        end
        table.insert(entries, 1, { kind = kind, name = name, x = x, y = y, area = area, id = id })
        while #entries > Opt("maxRows") do table.remove(entries) end
        Layout()
    end
    return true   -- hide the data line itself
end)

-- ---------------------------------------------------------------- options panel
local options = CreateFrame("Frame", "ArpgUniqueAlertOptions", UIParent)
options:Hide()   -- the Interface Options window shows it
options.name = "ArpgUI Alerts"
local head = options:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
head:SetPoint("TOPLEFT", 16, -16)
head:SetText("ArpgUI Alerts")
local sub = options:CreateFontString(nil, "ARTWORK", "GameFontHighlightSmall")
sub:SetPoint("TOPLEFT", head, "BOTTOMLEFT", 0, -6)
sub:SetText("Queue: a row at the bottom right (click to target).  Alert: banner, sound, chat line and TomTom arrow.")

local checks = {}
local function Check(key, label, x, y, onChange)
    local c = CreateFrame("CheckButton", "ArpgUniqueAlertOpt_" .. key, options, "InterfaceOptionsCheckButtonTemplate")
    c:SetPoint("TOPLEFT", options, "TOPLEFT", x, y)
    _G[c:GetName() .. "Text"]:SetText(label)
    c:SetScript("OnClick", function(self)
        SetOpt(key, self:GetChecked() and true or false)
        if onChange then onChange() end
    end)
    checks[key] = c
end
local colQueue, colAlert = 200, 290
local hq = options:CreateFontString(nil, "ARTWORK", "GameFontNormal")
hq:SetPoint("TOPLEFT", options, "TOPLEFT", colQueue, -64)
hq:SetText("Queue")
local ha = options:CreateFontString(nil, "ARTWORK", "GameFontNormal")
ha:SetPoint("TOPLEFT", options, "TOPLEFT", colAlert, -64)
ha:SetText("Alert")
for i, kind in ipairs(KINDS) do
    local yy = -84 - (i - 1) * 28
    local l = options:CreateFontString(nil, "ARTWORK", "GameFontHighlight")
    l:SetPoint("TOPLEFT", options, "TOPLEFT", 24, yy - 6)
    l:SetText(KIND[kind].color .. KIND[kind].label .. "|r")
    Check(kind .. "_queue", "", colQueue, yy)
    Check(kind .. "_alert", "", colAlert, yy)
end
Check("sound", "Play the raid-warning sound with an alert", 20, -84 - #KINDS * 28 - 16)
Check("tomtom", "Set a TomTom arrow with an alert (needs TomTom)", 20, -84 - #KINDS * 28 - 44)

-- fmt turns the stored value into the label text; onChange runs after the value is stored.
local function Slider(key, label, minV, maxV, step, x, y, width, fmt, onChange)
    local sl = CreateFrame("Slider", "ArpgUniqueAlertOpt_" .. key, options, "OptionsSliderTemplate")
    sl:SetWidth(width)
    sl:SetPoint("TOPLEFT", options, "TOPLEFT", x, y)
    sl:SetMinMaxValues(minV, maxV)
    sl:SetValueStep(step)
    _G[sl:GetName() .. "Low"]:SetText(fmt(minV))
    _G[sl:GetName() .. "High"]:SetText(fmt(maxV))
    local function Label(v) _G[sl:GetName() .. "Text"]:SetText(label .. ": " .. fmt(v)) end
    sl:SetScript("OnValueChanged", function(self, v)
        v = math.floor(v / step + 0.5) * step
        Label(v)
        if math.abs(Opt(key) - v) > step / 100 then
            SetOpt(key, v)
            onChange()
        end
    end)
    sl.Refresh = function() sl:SetValue(Opt(key)) Label(Opt(key)) end
    return sl
end
local function Yards(v) return string.format("%d yd", v) end
local function RangesChanged()
    if Opt("leaveRange") < Opt("alertRange") + 10 then SetOpt("leaveRange", Opt("alertRange") + 10) end
    SendRanges()
end
local sliderY = -84 - #KINDS * 28 - 96
local alertSlider = Slider("alertRange", "Alert when a monster comes within", 20, 500, 10, 24, sliderY, 260, Yards, RangesChanged)
local leaveSlider = Slider("leaveRange", "Drop it from the queue beyond", 50, 2000, 25, 24, sliderY - 50, 260, Yards, RangesChanged)

-- Queue box look (owner 2026-12-02), right-hand column.
local colBox = 370
local hb = options:CreateFontString(nil, "ARTWORK", "GameFontNormal")
hb:SetPoint("TOPLEFT", options, "TOPLEFT", colBox, -64)
hb:SetText("Queue box")
Check("newestOnTop", "Newest at the top", colBox - 4, -84, Layout)
Check("lock", "Lock the position", colBox - 4, -112, Layout)
local unlockHint = options:CreateFontString(nil, "ARTWORK", "GameFontHighlightSmall")
unlockHint:SetPoint("TOPLEFT", options, "TOPLEFT", colBox + 26, -140)
unlockHint:SetWidth(200)
unlockHint:SetJustifyH("LEFT")
unlockHint:SetText("Unlocked: drag the title line of the box.")
local sizeSlider = Slider("scale", "Size", 0.5, 2.0, 0.05, colBox + 4, -184, 200,
    function(v) return string.format("%d%%", v * 100 + 0.5) end, Layout)
local linesSlider = Slider("maxRows", "Lines", 1, ROW_CAP, 1, colBox + 4, -234, 200,
    function(v) return string.format("%d", v) end, Layout)

local function Btn(label, x, y, fn)
    local b = CreateFrame("Button", nil, options, "UIPanelButtonTemplate")
    b:SetSize(170, 22)
    b:SetPoint("TOPLEFT", options, "TOPLEFT", x, y)
    b:SetText(label)
    b:SetScript("OnClick", fn)
end
local btnY = sliderY - 100
Btn("Clear the queue", 20, btnY, function() wipe(entries) Layout() end)
Btn("Forget dismissed monsters", 200, btnY, function() wipe(ignored) end)
Btn("Reset the box position", colBox, -276, function() DB().pos = nil Layout() end)

options:SetScript("OnShow", function()
    for key, c in pairs(checks) do c:SetChecked(Opt(key)) end
    alertSlider.Refresh()
    leaveSlider.Refresh()
    sizeSlider.Refresh()
    linesSlider.Refresh()
end)

-- The server keeps the distances per character until logout: send them when entering the world.
local login = CreateFrame("Frame")
login:RegisterEvent("PLAYER_ENTERING_WORLD")
login:SetScript("OnEvent", function(self)
    self:UnregisterEvent("PLAYER_ENTERING_WORLD")
    SendRanges()
    Layout()   -- size, position and lock from the saved options
end)
InterfaceOptions_AddCategory(options)

SLASH_ARPGALERT1 = "/arpgalert"
SlashCmdList["ARPGALERT"] = function(msg)
    msg = string.lower(msg or "")
    if msg == "clear" then
        wipe(entries)
        Layout()
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI alerts: queue cleared")
    elseif msg == "forget" then
        wipe(ignored)
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI alerts: dismissed monsters are tracked again")
    elseif msg == "reset" then
        DB().pos = nil
        Layout()
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI alerts: queue box back at the bottom right")
    else
        -- Opening a category the first time needs two calls in this client version.
        InterfaceOptionsFrame_OpenToCategory(options)
        InterfaceOptionsFrame_OpenToCategory(options)
    end
end
