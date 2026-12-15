-- The two colocated triggers belong to Find Geth'xun (stage 5), after the Gyreworm.
UPDATE `conditions`
SET `SourceId` = 13
WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = 512
  AND `SourceId` = 10 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 44
  AND `ConditionTarget` = 0 AND `ConditionValue1` = 950 AND `ConditionValue2` = 4;

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 22, 1, s.`entryorguid`, s.`source_type`, 0, p.`type`, 0, p.`value1`, p.`value2`, 0, p.`negative`, 0, '', p.`comment`
FROM `smart_scripts` s
JOIN (
    SELECT 44 AS `type`, 950 AS `value1`, 4 AS `value2`, 0 AS `negative`, 'Doomhammer - only during Find Gethxun' AS `comment`
    UNION ALL SELECT 9, 40224, 0, 0, 'Doomhammer - The Hammer in the Deep in progress'
    UNION ALL SELECT 36, 0, 0, 0, 'Doomhammer - living scenario player'
    UNION ALL SELECT 1, 194353, 2, 1, 'Doomhammer - scene is not already playing'
) p
WHERE s.`id` = 0 AND s.`action_type` = 85 AND s.`action_param1` = 194353
  AND ((s.`source_type` = 0 AND s.`entryorguid` = -369208) OR (s.`source_type` = 13 AND s.`entryorguid` = 512))
  AND NOT EXISTS (SELECT 1 FROM `conditions` c WHERE c.`SourceTypeOrReferenceId` = 22 AND c.`SourceGroup` = 1
    AND c.`SourceEntry` = s.`entryorguid` AND c.`SourceId` = s.`source_type` AND c.`ElseGroup` = 0
    AND c.`ConditionTypeOrReference` = p.`type` AND c.`ConditionTarget` = 0
    AND c.`ConditionValue1` = p.`value1` AND c.`ConditionValue2` = p.`value2` AND c.`NegativeCondition` = p.`negative`);

-- End the Fel Blood spawn's chain after the existing Mylra scene handoff.
UPDATE `smart_scripts` s
LEFT JOIN `smart_scripts` next_row ON next_row.`entryorguid` = s.`entryorguid`
    AND next_row.`source_type` = s.`source_type` AND next_row.`id` = 2 AND next_row.`event_type` = 61
SET s.`link` = 0
WHERE s.`entryorguid` = -369208 AND s.`source_type` = 0 AND s.`id` = 1 AND s.`link` = 2
  AND s.`action_type` = 45 AND s.`action_param1` = 4 AND s.`action_param2` = 4
  AND next_row.`id` IS NULL;
