-- Unique alert (change m10-unique-alert, owner 2026-11-29): replaces _NPCScan. _NPCScan finds each monster only once (it
-- watches the client's creature cache, which add-ons cannot clear). The server knows where its Superuniques, Treasure
-- Goblins and the classic Blizzard rares are, and sends a hidden line when one comes near (Arpg.Superunique.AlertRange):
--   ARPGU|<kind>|<name>|<map x>|<map y>|<yards>|<area>        kind = superunique / goblin / rare
-- Shown as: raid-warning banner + sound, a chat line with coordinates, a TomTom arrow (if TomTom is loaded), and a row in
-- the queue at the bottom right (newest on top, up to MAX_ROWS): left-click targets it, right-click dismisses it, rows
-- expire after ROW_SECONDS. The rows are secure buttons, which the game only lets add-ons change out of combat: an alert in
-- combat still shows the banner/sound/chat at once and joins the queue when the fight ends.
-- /arpgalert             on/off
-- /arpgalert sound       sound on/off
-- /arpgalert tomtom      TomTom arrows on/off
-- /arpgalert clear       empty the queue

local MAX_ROWS, ROW_SECONDS = 6, 120
local defaults = { enabled = true, sound = true, tomtom = true }
local function Opt(key)
    ArpgUIDB = ArpgUIDB or {}
    ArpgUIDB.uniqueAlert = ArpgUIDB.uniqueAlert or {}
    local o = ArpgUIDB.uniqueAlert
    if o[key] == nil then o[key] = defaults[key] end
    return o[key]
end
local function SetOpt(key, v)
    Opt(key)
    ArpgUIDB.uniqueAlert[key] = v
end

local KIND = {
    superunique = { color = "|cffff8000", label = "Unique" },
    goblin      = { color = "|cffffd200", label = "Goblin" },
    rare        = { color = "|cff4fc3f7", label = "Rare" },
}

-- Queue panel (bottom right, above the bags / action bars).
local panel = CreateFrame("Frame", "ArpgUniqueQueue", UIParent)
panel:SetSize(270, 20)
panel:SetPoint("BOTTOMRIGHT", UIParent, "BOTTOMRIGHT", -40, 260)
local title = panel:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
title:SetPoint("BOTTOMLEFT", panel, "BOTTOMLEFT", 2, 0)
title:SetText("Nearby rares (click: target, right-click: dismiss)")
panel:Hide()

local rows = {}
for i = 1, MAX_ROWS do
    local b = CreateFrame("Button", "ArpgUniqueQueueRow" .. i, panel, "SecureActionButtonTemplate,UIPanelButtonTemplate")
    b:SetSize(270, 22)
    b:SetPoint("BOTTOM", panel, "TOP", 0, (i - 1) * 24)
    b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    b:SetAttribute("type1", "macro")
    b:SetAttribute("type2", nil)           -- right-click: no secure action, PostClick dismisses
    local fs = b:GetFontString()
    if fs then fs:SetJustifyH("LEFT") fs:SetPoint("LEFT", b, "LEFT", 8, 0) end
    b:Hide()
    rows[i] = b
end

local entries, pending = {}, false   -- entries: newest first { kind, name, x, y, area, at }

local function Layout()
    if InCombatLockdown() then
        pending = true
        return
    end
    pending = false
    local now = GetTime()
    for i = #entries, 1, -1 do
        if now - entries[i].at > ROW_SECONDS then table.remove(entries, i) end
    end
    for i = 1, MAX_ROWS do
        local e, b = entries[i], rows[i]
        if e then
            local k = KIND[e.kind] or KIND.superunique
            b:SetAttribute("macrotext1", "/targetexact " .. e.name)
            b:SetText(string.format("%s%s|r %s  |cffaaaaaa(%.0f, %.0f)|r", k.color, k.label, e.name, e.x, e.y))
            b.entry = e
            b:Show()
        else
            b.entry = nil
            b:Hide()
        end
    end
    if entries[1] then panel:Show() else panel:Hide() end
end

for i = 1, MAX_ROWS do
    rows[i]:SetScript("PostClick", function(self, button)
        if button == "RightButton" and self.entry then
            for j, e in ipairs(entries) do
                if e == self.entry then table.remove(entries, j) break end
            end
            Layout()
        end
    end)
end

local ticker = CreateFrame("Frame")
ticker:RegisterEvent("PLAYER_REGEN_ENABLED")
ticker:SetScript("OnEvent", function() if pending then Layout() end end)
local acc = 0
ticker:SetScript("OnUpdate", function(_, dt)
    acc = acc + dt
    if acc < 5 then return end
    acc = 0
    if entries[1] and GetTime() - entries[#entries].at > ROW_SECONDS then Layout() end
end)

-- TomTom v50400: AddMFWaypoint(map, floor, x, y, opts) with x/y 0-1 (AddWaypoint is the old (x, y, desc) form - passing
-- the map there put the arrow at "x = map id", 2400 yd away; owner 2026-11-29).
local function AddTomTom(name, x, y)
    if not Opt("tomtom") or not TomTom or not TomTom.AddMFWaypoint then return end
    SetMapToCurrentZone()
    local mapId, floor = GetCurrentMapAreaID(), GetCurrentMapDungeonLevel()
    pcall(TomTom.AddMFWaypoint, TomTom, mapId, floor, x / 100, y / 100,
        { title = name, persistent = false, minimap = true, world = true, cleardistance = 15 })
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGU|" then return false end
    if not Opt("enabled") then return true end
    local _, kind, name, x, y, dist, area = strsplit("|", msg)
    x, y, dist = tonumber(x) or 0, tonumber(y) or 0, tonumber(dist) or 0
    local k = KIND[kind] or KIND.superunique
    RaidNotice_AddMessage(RaidWarningFrame, string.format("%s%s|r nearby!", k.color, name), ChatTypeInfo["RAID_WARNING"])
    if Opt("sound") then PlaySound("RaidWarning") end
    DEFAULT_CHAT_FRAME:AddMessage(string.format("%s[%s]|r %s - %s (%.1f, %.1f), %d yd", k.color, k.label, name,
        (area and area ~= "") and area or GetZoneText(), x, y, dist))
    AddTomTom(name, x, y)
    for i = #entries, 1, -1 do   -- the same name again (a respawn): move it to the top
        if entries[i].name == name then table.remove(entries, i) end
    end
    table.insert(entries, 1, { kind = kind, name = name, x = x, y = y, area = area, at = GetTime() })
    while #entries > MAX_ROWS do table.remove(entries) end
    Layout()
    return true   -- hide the data line itself
end)

SLASH_ARPGALERT1 = "/arpgalert"
SlashCmdList["ARPGALERT"] = function(msg)
    msg = string.lower(msg or "")
    if msg == "clear" then
        wipe(entries)
        Layout()
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI unique alert: queue cleared")
        return
    end
    local key = (msg == "sound" or msg == "tomtom") and msg or "enabled"
    SetOpt(key, not Opt(key))
    DEFAULT_CHAT_FRAME:AddMessage(string.format("ArpgUI unique alert: %s %s", key == "enabled" and "alerts" or key,
        Opt(key) and "on" or "off"))
end
