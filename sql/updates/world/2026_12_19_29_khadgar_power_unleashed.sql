-- The optional Glade exit uses Khadgar's Portal art and keeps the placed Ley Portal behavior.
UPDATE `gameobject_template` SET `ScriptName`='go_nagrand_power_unleashed_portal'
WHERE `entry`=230872 AND `type`=22 AND `Data0`=171600 AND `ScriptName` IN ('','go_nagrand_power_unleashed_portal');
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1028 AND `MiscValue`=841 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(169470,'spell_nagrand_power_unleashed_portal'),(169473,'spell_talador_ritual_anchor'),
(169472,'spell_talador_khadgar_task_credit'),(169472,'spell_talador_ritual_arrival');
INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (7897,'at_talador_khadgar_column')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);
DELETE FROM `areatrigger_actions` WHERE `entry`=3227 AND `customEntry`=7897 AND `id`=0 AND `actionType`=15 AND `targetFlags`=4194304;
INSERT INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (3227,7897,0,1,15,4194304,173462,'Khadgar Column of Light: acknowledge entry by the ritual owner');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16796 AND `SourceEntry` IN (2,4,5)
  AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0 AND `ConditionValue1`=36004;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16796,2,0,0,9,0,36004,0,0,0,0,'','Power Unleashed: begin the native tower ritual while incomplete'),
(15,16796,4,0,0,9,0,36004,0,0,1,0,'','Power Unleashed: hide duplicate ritual text while option 2 applies'),
(15,16796,5,0,0,9,0,36004,0,0,1,0,'','Power Unleashed: hide duplicate ritual text while option 2 applies');
