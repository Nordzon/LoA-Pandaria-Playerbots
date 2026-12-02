-- Owner 2026-12-02 (Morda): "We're Here to Do One Thing, Maybe Two..." (25945) stayed grey at Saurboz. It is an event quest
-- (SpecialFlags 2: credit only from the Krom'gar Wagon ride to the Fold); a player who reaches the Fold any other way can
-- never finish it. Make it a plain "report to Saurboz" quest. Idempotent. Revert: SET SpecialFlags = SpecialFlags | 2.
UPDATE `quest_template_addon` SET `SpecialFlags` = `SpecialFlags` & ~2 WHERE `ID` = 25945;
