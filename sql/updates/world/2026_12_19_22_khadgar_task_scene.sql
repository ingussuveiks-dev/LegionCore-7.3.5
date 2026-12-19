-- Khadgar's original plan option starts the personal, faction-specific ring scene.
UPDATE `creature_template` SET `ScriptName`='npc_talador_khadgar_task'
WHERE `entry`=83823 AND `AIName`='' AND `ScriptName`='';

UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE (`SceneScriptPackageID`,`MiscValue`) IN ((977,825),(1027,876))
  AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 167842,'spell_talador_khadgar_task_credit' WHERE NOT EXISTS (
    SELECT 1 FROM `spell_script_names` WHERE `spell_id`=167842 AND `ScriptName`='spell_talador_khadgar_task_credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16796 AND `SourceEntry`=0
  AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0
  AND `ConditionValue1`=35989 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16796,0,0,0,9,0,35989,0,0,0,0,'','Khadgar''s Task: hear the plan while the quest is incomplete');
