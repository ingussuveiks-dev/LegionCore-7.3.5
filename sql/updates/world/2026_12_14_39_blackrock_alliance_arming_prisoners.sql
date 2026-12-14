-- Prepare for Battle (Alliance) plays the native Alliance Arming Prisoners package 981.
UPDATE `spell_area`
SET `spell` = 167887
WHERE `spell` = 163246 AND `area` = 7043 AND `quest_start` = 35019 AND `quest_start_status` = 64
  AND `quest_end` = 34439 AND `quest_end_status` = 1 AND `autocast` = 1;
