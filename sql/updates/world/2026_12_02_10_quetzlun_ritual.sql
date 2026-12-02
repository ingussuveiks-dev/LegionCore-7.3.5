-- The 26972 kit's native aura sends event 18858 at the original ritual focus.
START TRANSACTION;

UPDATE `creature_template` SET `AIName`='SmartAI', `ScriptName`='npc_quetzlun_ritual_bunny'
WHERE `entry`=23837 AND `AIName` IN ('','SmartAI') AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_quetzlun_prophet'
WHERE `entry`=28671 AND `AIName`='SmartAI' AND `ScriptName`='';

-- Keep the five original channels and the prophet's speech and spirit summons.
-- The scoped receiver replaces the previous nearest-player handoff and morph.
UPDATE `smart_scripts` SET `link`=0
WHERE `entryorguid`=23837 AND `source_type`=0 AND `id`=0 AND `event_type`=54 AND `action_type`=11 AND `action_param1`=52388 AND `link`=1;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=23837 AND `source_type`=0 AND `id`=1 AND `event_type`=61 AND `action_type`=45 AND `target_param1`=28671;
UPDATE `smart_scripts` SET `target_type`=7,`target_param1`=0
WHERE `entryorguid`=28671 AND `source_type`=0 AND `id` IN (0,1) AND `target_type`=21;
UPDATE `smart_scripts`
SET `action_type`=45,`action_param1`=0,`action_param2`=2,`comment`='Quetzlun Prophet - Finish the original ritual after the spirit reclaims power'
WHERE `entryorguid`=2867100 AND `source_type`=9 AND `id`=7 AND `action_type`=36 AND `action_param1`=28795;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=2867100 AND `source_type`=9 AND
  ((`id`=5 AND `action_type`=28 AND `action_param1`=53143) OR
   (`id`=8 AND `action_type`=19 AND `action_param1`=320) OR
   (`id`=9 AND `action_type`=11 AND `action_param1`=52354) OR
   (`id`=10 AND `action_type`=49));
UPDATE `smart_scripts` SET `event_param1`=5100,`event_param2`=5100
WHERE `entryorguid`=2867100 AND `source_type`=9 AND `id`=6 AND `action_type`=1 AND `action_param1`=4;

-- A template update keeps the placed prophet's AI, so it needs the drained form's original combat row.
INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`event_type`,`event_phase_mask`,`event_chance`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES
(28671,0,5,2,1,100,0,70,30000,30000,11,54601,1,'Drained Prophet - On health below 70% - Spellcast Serpent Form'),
(28671,0,6,38,0,100,0,3,0,0,22,1,1,'Drained Prophet - Enable the transformed form combat phase');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,52366,0,0,9,0,12685,0,0,0,0,'','The ritual kit requires You Reap What You Sow'),
(22,1,23837,0,0,9,0,12685,0,0,0,0,'','Ritual bunny requires the original active quest on its summoner'),
(22,1,23837,0,0,1,0,52366,0,0,0,0,'','Ritual bunny is summoned by the original ritual kit aura');

INSERT IGNORE INTO `creature_addon` (`guid`,`auras`) VALUES (64212,'53143');

COMMIT;
