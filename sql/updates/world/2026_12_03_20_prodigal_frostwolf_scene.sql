-- The native 163452 scene and its marker apply in the Quarry while quest 34437 is in the log.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 163452 AND `area` = 7043 AND `autocast` = 1
  AND `quest_start` = 34437 AND `quest_start_status` = 10
  AND `quest_end` = 34437 AND `quest_end_status` = 64;
