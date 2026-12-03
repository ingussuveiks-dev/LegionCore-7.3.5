-- Gul'dan's Freedom is presented after the existing five objectives and before turn-in.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 159260 AND `area` = 7025 AND `autocast` = 1 AND `quest_start` = 34393
  AND `quest_start_status` = 2 AND `quest_end` = 34393 AND `quest_end_status` = 64;
