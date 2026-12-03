-- ArpgUI: our zone level ranges on the world map (m16-map-zone-levels).
-- Data: ZoneLevelData.lua, generated from arpg_zone_level (the ranges world scaling + the loot ceiling use) by
--   py -I arpg/client-patch/build-client-patch.py --addon-data
-- * Hover a zone on a continent map: "Westfall (10-18, up to 33)" replaces Blizzard's stock range. "up to" = zone max +
--   Arpg.Scale.ZoneCapAbove, the highest level monsters there scale to. Zones without a cap: "(scales with you)".
-- * Continent maps show every zone's range at its centre (toggle: /arpgmap labels).
-- * A zone map shows its own range along the bottom.
-- Colours follow Blizzard's map: red/orange above you, yellow in range, green/grey below.
local D = ArpgZoneLevelData
if not D or not WorldMapButton or not WorldMapDetailFrame then return end

local function Opt()
    ArpgUIAccountDB = ArpgUIAccountDB or {}
    ArpgUIAccountDB.mapLevels = ArpgUIAccountDB.mapLevels or {}
    local o = ArpgUIAccountDB.mapLevels
    if o.labels == nil then o.labels = true end
    return o
end

local function Color(lo, hi)
    local pl, c = UnitLevel("player"), nil
    if hi == 0 then
        c = QuestDifficultyColors["difficult"]
    elseif pl < lo then
        c = GetQuestDifficultyColor(lo)
    elseif pl > hi then
        c = GetQuestDifficultyColor(hi - 2)   -- like Blizzard: zones fully below you aren't yellow
    else
        c = QuestDifficultyColors["difficult"]
    end
    return ConvertRGBtoColorString(c)
end

-- long: hover / zone line text; short: continent label (nil = no label for uncapped zones like capitals)
local function RangeText(z, long)
    if z[2] == 0 then return long and "scales with you" or nil end
    if long then return z[1] .. "-" .. z[2] .. ", up to " .. (z[2] + D.capAbove) end
    return z[1] .. "-" .. z[2]
end

-- Hover: runs right after Blizzard's WorldMapButton_OnUpdate wrote the label (same cursor math to find the zone file).
WorldMapButton:HookScript("OnUpdate", function(self)
    if WorldMapFrame.poiHighlight or WorldMapFrame.maelstromZoneText or not self:IsMouseOver() then return end
    local name = WorldMapFrame.areaName
    if not name then return end
    local x, y = GetCursorPosition()
    local s = self:GetEffectiveScale()
    local cx, cy = self:GetCenter()
    local w, h = self:GetWidth(), self:GetHeight()
    local _, file = UpdateMapHighlight((x / s - (cx - w / 2)) / w, (cy + h / 2 - y / s) / h)
    local z = file and D.zones[file]
    if z then
        WorldMapFrameAreaLabel:SetText(name .. Color(z[1], z[2]) .. " (" .. RangeText(z, true) .. ")|r")
    end
end)

-- Continent labels + zone line. Text only: the overlay takes no mouse, so clicks still reach the map.
local overlay = CreateFrame("Frame", nil, WorldMapButton)
overlay:SetAllPoints(WorldMapButton)
overlay:SetFrameLevel(WorldMapButton:GetFrameLevel() + 2)
local pool, used = {}, 0
local zoneLine = overlay:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
zoneLine:SetPoint("BOTTOM", overlay, "BOTTOM", 0, 12)

local function Label(i)
    local fs = pool[i]
    if not fs then
        fs = overlay:CreateFontString(nil, "OVERLAY", "GameFontNormal")
        local font, size = fs:GetFont()
        fs:SetFont(font, size, "OUTLINE")
        pool[i] = fs
    end
    return fs
end

local function Refresh()
    used = 0
    zoneLine:SetText("")
    if WorldMapFrame:IsShown() then
        local W, H = overlay:GetWidth(), overlay:GetHeight()
        local list = Opt().labels and GetCurrentMapZone() == 0 and D.labels[GetCurrentMapAreaID()]
        if list and W > 0 then
            for _, l in ipairs(list) do
                local z = D.zones[l[1]]
                local text = z and RangeText(z, false)
                if text then
                    used = used + 1
                    local fs = Label(used)
                    fs:ClearAllPoints()
                    fs:SetPoint("CENTER", overlay, "TOPLEFT", l[2] * W, -l[3] * H)
                    fs:SetText(Color(z[1], z[2]) .. text .. "|r")
                    fs:Show()
                end
            end
        elseif GetCurrentMapZone() > 0 then
            local file = GetMapInfo()
            local z = file and D.zones[file]
            if z then
                zoneLine:SetText(Color(z[1], z[2]) .. "Level " .. RangeText(z, true) .. "|r")
            end
        end
    end
    for i = used + 1, #pool do pool[i]:Hide() end
end

overlay:SetScript("OnSizeChanged", Refresh)
WorldMapFrame:HookScript("OnShow", Refresh)
local events = CreateFrame("Frame")
events:RegisterEvent("WORLD_MAP_UPDATE")
events:RegisterEvent("PLAYER_LEVEL_UP")
events:SetScript("OnEvent", function()
    if WorldMapFrame:IsShown() then Refresh() end
end)

SLASH_ARPGMAP1 = "/arpgmap"
SlashCmdList["ARPGMAP"] = function(msg)
    msg = (msg or ""):lower()
    if msg == "labels" then
        Opt().labels = not Opt().labels
        print("|cffffd100ArpgUI map:|r zone level labels " .. (Opt().labels and "on" or "off"))
        Refresh()
    else
        print("|cffffd100ArpgUI map:|r /arpgmap labels - show/hide the level ranges on continent maps (hover text always on)")
    end
end
