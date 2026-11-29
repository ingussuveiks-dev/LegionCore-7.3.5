-- Give the actual area-entry objective a receipt using the original Legion triggers.
START TRANSACTION;

UPDATE `areatrigger_scripts`
SET `ScriptName`='at_quest_arrival'
WHERE `entry` IN(5881,6571) AND `ScriptName`='SmartTrigger';

DELETE ss FROM `smart_scripts` ss JOIN `areatrigger_scripts` at ON at.`entry`=ss.`entryorguid`
WHERE at.`ScriptName`='at_quest_arrival' AND ss.`source_type`=2 AND ss.`id`=0 AND ss.`link`=0
  AND ss.`event_type`=46 AND ss.`action_type`=15 AND ss.`target_type`=7
  AND (ss.`entryorguid`,ss.`event_param1`,ss.`action_param1`) IN((5881,5881,25621),(6571,6571,28635));

COMMIT;
