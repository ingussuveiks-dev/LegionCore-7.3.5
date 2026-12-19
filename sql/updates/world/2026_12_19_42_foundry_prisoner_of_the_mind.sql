-- Restore Khadgar's original interrogation scene and spell credit.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1013 AND `MiscValue`=858 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (170610,'spell_talador_khadgar_task_credit');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,36017,0,0,8,0,36014,0,0,0,0,'','Prisoner of the Mind: Blackhand''s Secret rewarded'),
(19,0,36017,0,0,8,0,36016,0,0,0,0,'','Prisoner of the Mind: The Unbroken Circle rewarded'),
(14,16796,24673,0,0,9,0,36017,0,0,0,0,'','Prisoner of the Mind: original interrogation prompt'),
(15,16796,6,0,0,9,0,36017,0,0,0,0,'','Prisoner of the Mind: follow Khadgar to Garona');
