-- Death Knights from level 1 (change m15-death-knight-level-one, owner 2026-12-01): the server gives every class a talent
-- tier every 15 levels; the client's talent window lists Death Knight tiers at 56/57/58/60/75/90 (CLASS_TALENT_LEVELS).
-- Make it show 15/30/45/60/75/90 like every other class. The table lives in FrameXML (Constants) or the load-on-demand
-- Blizzard_TalentUI, so it is patched at login and again when the talent UI loads.
local function Fix()
    if type(CLASS_TALENT_LEVELS) == "table" then
        CLASS_TALENT_LEVELS.DEATHKNIGHT = CLASS_TALENT_LEVELS.DEFAULT or { 15, 30, 45, 60, 75, 90 }
    end
end

local f = CreateFrame("Frame")
f:RegisterEvent("PLAYER_LOGIN")
f:RegisterEvent("ADDON_LOADED")
f:SetScript("OnEvent", function(_, event, name)
    if event == "PLAYER_LOGIN" or name == "Blizzard_TalentUI" then Fix() end
end)
Fix()
