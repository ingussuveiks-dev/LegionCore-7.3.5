-- The Scrying Game uses the original scene 845 and native kill-credit spell 169746.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1002 AND `MiscValue`=845 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (169746,'spell_talador_khadgar_task_credit');

-- Keep the native second scrying option and hold the later duplicate text until this ritual is finished.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16796 AND `SourceEntry` IN (4,5)
  AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0 AND `ConditionValue1`=36005;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16796,4,0,0,9,0,36005,0,0,0,0,'','The Scrying Game: native ritual option while incomplete'),
(15,16796,5,0,0,9,0,36005,0,0,1,0,'','The Scrying Game: later dialogue resumes after the ritual is complete');

-- Text 24600 is the original 86569 prompt about the prepared spell components.
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (16796,24600);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=14 AND `SourceGroup`=16796 AND `SourceEntry`=24600
  AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0 AND `ConditionValue1`=36005;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(14,16796,24600,0,0,9,0,36005,0,0,0,0,'','The Scrying Game: native ritual prompt while incomplete');
