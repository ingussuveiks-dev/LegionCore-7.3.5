-- Restore the authored Breaking Badness scene, its owned combat, and the original cleanup credit.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1384 AND `MiscValue`=950 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(180336,'spell_talador_khadgar_task_credit'),(180347,'spell_talador_garona_demon'),(180348,'spell_talador_garona_timing');
INSERT IGNORE INTO `spell_target_position`
(`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
VALUES (180347,1116,3229.61,788.092,81.2035,2.914);

UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`faction`=14,`BaseAttackTime`=2000,`ScriptName`='npc_talador_garona_demon'
WHERE `Entry`=90674 AND `minlevel`=1 AND `maxlevel`=1 AND `faction`=35 AND `BaseAttackTime`=0
  AND COALESCE(`ScriptName`,'')='' AND COALESCE(`AIName`,'')='';

-- Match the recorded level-100 encounter health using this core's base health.
UPDATE `creature_template_wdb` SET `HpMulti`=2.29 WHERE `Entry`=90674 AND `HpMulti`=7;

INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (8608,'at_talador_garona_mind_fog');
INSERT IGNORE INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`) VALUES
(3899,8608,0,1,15,4194304,181397,'Mind Fog: slow the owner while in the original cloud'),
(3899,8608,1,2,15,4194304,181397,'Mind Fog: remove the cloud caster slow when the owner leaves');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,37836,0,0,8,0,37834,0,0,0,0,'','Breaking Badness: Orb of Dominion rewarded'),
(15,16796,7,0,0,9,0,37836,0,0,0,0,'','Breaking Badness: assist Khadgar from the original gossip');
