-- The Battle of the Forge uses the same faction race masks as Prepare for Battle in 7.3.5.
UPDATE `spell_area`
SET `racemask` = CASE `spell` WHEN 161074 THEN 824181837 WHEN 161168 THEN 234881970 END
WHERE (`spell`, `racemask`) IN ((161074, 18875469), (161168, 33555378))
  AND `area` = 7043 AND `quest_start` = 34439 AND `quest_start_status` = 8
  AND `quest_end` = 0 AND `quest_end_status` = 74 AND `aura_spell` = 0
  AND `classmask` = 0 AND `active_event` = 0 AND `gender` = 2 AND `autocast` = 1;
