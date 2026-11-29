-- Restore Mosshoof Courser's enrage emote for the existing SmartAI link.
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,
    `Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT cast_event.`entryorguid`,0,0,'',16,0,100,0,0,0,10677,'Mosshoof Courser - Enrage'
FROM `smart_scripts` AS cast_event
JOIN `smart_scripts` AS talk
    ON talk.`entryorguid`=cast_event.`entryorguid` AND talk.`source_type`=0
    AND talk.`id`=cast_event.`link` AND talk.`link`=0 AND talk.`event_type`=61
    AND talk.`action_type`=1 AND talk.`action_param1`=0 AND talk.`target_type`=1
WHERE cast_event.`entryorguid`=8761 AND cast_event.`source_type`=0 AND cast_event.`id`=0
    AND cast_event.`link`=1 AND cast_event.`event_type`=2 AND cast_event.`action_type`=11
    AND cast_event.`action_param1`=8599 AND cast_event.`target_type`=1
    AND NOT EXISTS (
        SELECT 1 FROM `creature_text` AS existing
        WHERE existing.`CreatureID`=cast_event.`entryorguid` AND existing.`GroupID`=0
    );
