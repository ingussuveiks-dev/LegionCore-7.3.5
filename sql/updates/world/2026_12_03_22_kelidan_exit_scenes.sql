-- Keep the faction-specific departure scenes during the fight and Ner'zhul's reveal after the real victory.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `area` = 7042 AND `autocast` = 1 AND `quest_start` = `quest_end`
  AND ((`spell` = 161140 AND `quest_start` = 34436 AND `quest_start_status` = 8 AND `quest_end_status` = 66)
    OR (`spell` = 161183 AND `quest_start` = 34741 AND `quest_start_status` = 8 AND `quest_end_status` = 66)
    OR (`spell` = 163772 AND `quest_start` IN (34436,34741) AND `quest_start_status` = 2 AND `quest_end_status` = 64));
