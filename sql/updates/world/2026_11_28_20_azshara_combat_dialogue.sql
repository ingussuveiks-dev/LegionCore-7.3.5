-- Restore the existing group-0 links using the 26972 broadcast records.
-- Leave a populated local group untouched, including custom variants.
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,
    `Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT talk.`entryorguid`, 0, line.`id`, '', line.`chat_type`, 0, line.`weight`,
       0, 0, 0, line.`broadcast_id`, 'Azshara combat dialogue'
FROM (
    SELECT 36147 AS `entry`, 3 AS `root_id`, 4 AS `talk_id`, 2 AS `event_id`, 8599 AS `spell_id`,
           0 AS `id`, 16 AS `chat_type`, 100 AS `weight`, 10677 AS `broadcast_id`
    UNION ALL SELECT 36384,0,1,9,68664,0,12,50,60200
    UNION ALL SELECT 36384,0,1,9,68664,1,12,50,36367
    UNION ALL SELECT 36384,0,1,9,68664,2,12,50,36368
    UNION ALL SELECT 36385,0,1,9,68658,0,12,50,60200
    UNION ALL SELECT 36385,0,1,9,68658,1,12,50,36367
    UNION ALL SELECT 36385,0,1,9,68658,2,12,50,36368
) AS line
JOIN `smart_scripts` AS cast_event
    ON cast_event.`entryorguid`=line.`entry` AND cast_event.`source_type`=0
    AND cast_event.`id`=line.`root_id` AND cast_event.`link`=line.`talk_id`
    AND cast_event.`event_type`=line.`event_id` AND cast_event.`action_type`=11
    AND cast_event.`action_param1`=line.`spell_id`
JOIN `smart_scripts` AS talk
    ON talk.`entryorguid`=cast_event.`entryorguid` AND talk.`source_type`=0
    AND talk.`id`=line.`talk_id` AND talk.`link`=0 AND talk.`event_type`=61
    AND talk.`action_type`=1 AND talk.`action_param1`=0 AND talk.`target_type`=1
WHERE NOT EXISTS (
    SELECT 1 FROM `creature_text` AS existing
    WHERE existing.`CreatureID`=line.`entry` AND existing.`GroupID`=0
);
