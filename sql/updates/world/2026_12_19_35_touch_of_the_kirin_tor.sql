-- Bind the surviving chapter 10 ritual with its original beam, scene and finish spell.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=1008 AND `MiscValue`=853 AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(170197,'spell_talador_ritual_anchor'), (170199,'spell_talador_khadgar_task_credit');

-- Khadgar's original option 5 and BroadcastText 86713 are exclusive to the incomplete tier-two upgrade.
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (16796,24622);
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16796,5,0,0,9,0,36007,0,0,0,0,'','Touch of the Kirin-Tor: original ring upgrade option'),
(15,16796,5,0,0,8,0,36006,0,0,0,0,'','Touch of the Kirin-Tor: upgrade after Cordana reward'),
(14,16796,24622,0,0,9,0,36007,0,0,0,0,'','Touch of the Kirin-Tor: original ring upgrade prompt'),
(14,16796,24622,0,0,8,0,36006,0,0,0,0,'','Touch of the Kirin-Tor: prompt after Cordana reward');
