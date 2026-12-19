-- Restore the original chapter 12 scene and its private beam and spell-completion receipts.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1012 AND `MiscValue`=857 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(174588,'spell_talador_ritual_anchor'),(174577,'spell_talador_ring_vision'),(170590,'spell_talador_khadgar_task_credit');

INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (7956,'at_talador_khadgar_column');
INSERT IGNORE INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (3286,7956,0,1,15,4194304,174577,'The Unbroken Circle: acknowledge contact by the vision owner');

INSERT IGNORE INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`)
VALUES (16796,3,0,'I''m ready, Archmage.',86414);
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,36016,0,0,8,0,36009,0,0,0,0,'','The Unbroken Circle: Heart of the Fury rewarded'),
(19,0,36016,0,0,8,0,36010,0,0,0,0,'','The Unbroken Circle: Flamebender Tome rewarded'),
(19,0,36016,0,0,8,0,36012,0,0,0,0,'','The Unbroken Circle: Reverse Piracy rewarded'),
(19,0,36016,0,0,8,0,36013,0,0,0,0,'','The Unbroken Circle: Might of the Elemental Lords rewarded'),
(14,16796,24667,0,0,9,0,36016,0,0,0,0,'','The Unbroken Circle: original ring ritual prompt'),
(15,16796,3,0,0,9,0,36016,0,0,0,0,'','The Unbroken Circle: begin the ring ritual');
