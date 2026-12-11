-- Run Away reveals Khadgar during The Cost of War, before Blaze of Glory begins.
-- Keep the existing spell condition that prevents replay after scene 621 is acknowledged.
UPDATE `spell_area`
SET `quest_end`=0, `quest_start_status`=10, `quest_end_status`=0
WHERE `spell`=158985 AND `area`=7025 AND `quest_start`=34420 AND `quest_end`=34422
    AND `autocast`=1 AND `quest_start_status`=74 AND `quest_end_status`=74;
