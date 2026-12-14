-- Stop Cave to Ridge at the weapon reward and Arming Prisoners on accepting The Battle of the Forge.
UPDATE `spell_area`
SET `quest_end_status` = CASE `spell` WHEN 163770 THEN 11 ELSE 1 END
WHERE `area` = 7043 AND `autocast` = 1
  AND ((`spell` = 163770 AND `quest_start_status` = 66 AND `quest_end_status` = 64
    AND ((`quest_start` = 34741 AND `quest_end` = 35005)
      OR (`quest_start` = 34436 AND `quest_end` = 35019)))
    OR (`spell` = 163246 AND `quest_start` IN (35005, 35019) AND `quest_start_status` = 64
      AND `quest_end` = 34439 AND `quest_end_status` = 74));
