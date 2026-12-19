-- The native group death reward now matches the active Scalding Chasm totem owner.
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND
((`entryorguid` IN (41644,42051) AND `id`=0 AND `event_type`=6 AND `action_type`=45
  AND `action_param1`=0 AND `action_param2`=1 AND `target_type`=11 AND `target_param1`=42054 AND `target_param2`=15) OR
 (`entryorguid`=42054 AND `id`=0 AND `event_type`=38 AND `event_param1`=0 AND `event_param2`=1
  AND `action_type`=33 AND `action_param1`=42027 AND `target_type`=23));

-- Keep the matching archived Defiler combat behaviour after replacing the death shortcut.
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`target_type`,`comment`) VALUES
(41644,0,0,0,0,100,5000,8000,14000,15000,11,13860,2,'Faceless Defiler - Cast Mind Blast'),
(42051,0,0,0,0,100,5000,8000,14000,15000,11,13860,2,'Faceless Defiler - Cast Mind Blast');

UPDATE `creature_template` SET `AIName`='' WHERE `entry`=42054 AND `AIName`='SmartAI' AND `ScriptName`=''
AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=42054 AND `source_type`=0);

INSERT IGNORE INTO `creature_template_addon` (`entry`,`path_id`,`mount`,`bytes1`,`bytes2`,`emote`,`auras`)
VALUES (42054,0,0,0,1,0,'78368');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
 `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,78523,0,0,31,0,3,41644,0,0,0,'','Confinement visual - Faceless Defiler'),
(13,1,78523,0,1,31,0,3,42051,0,0,0,'','Confinement visual - Faceless Defiler');
