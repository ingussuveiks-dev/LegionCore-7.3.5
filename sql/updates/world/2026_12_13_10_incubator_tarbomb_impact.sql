-- The actual Sticky Tarbomb impact only selects the three Incubator credit actors.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(13,1,156101,0,0,31,0,3,77539,0,0,0,'','Sticky Tarbomb selects the north incubator'),
(13,1,156101,0,1,31,0,3,77702,0,0,0,'','Sticky Tarbomb selects the west incubator'),
(13,1,156101,0,2,31,0,3,77703,0,0,0,'','Sticky Tarbomb selects the south incubator'),
(22,1,-333422,0,0,9,0,34073,0,0,0,0,'','North incubator requires Burn Them Down'),
(22,1,-333431,0,0,9,0,34073,0,0,0,0,'','West incubator requires Burn Them Down'),
(22,1,-333441,0,0,9,0,34073,0,0,0,0,'','South incubator requires Burn Them Down'),
(22,1,-333422,0,0,2,0,109164,1,0,0,0,'','North incubator requires the issued tarbomb'),
(22,1,-333431,0,0,2,0,109164,1,0,0,0,'','West incubator requires the issued tarbomb'),
(22,1,-333441,0,0,2,0,109164,1,0,0,0,'','South incubator requires the issued tarbomb');

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry` IN (77539,77702,77703) AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
(-333422,0,0,0,8,0,100,0,156101,0,0,0,11,156372,2,7,'North incubator - on tarbomb impact - cast native north credit'),
(-333431,0,0,0,8,0,100,0,156101,0,0,0,11,156711,2,7,'West incubator - on tarbomb impact - cast native west credit'),
(-333441,0,0,0,8,0,100,0,156101,0,0,0,11,156712,2,7,'South incubator - on tarbomb impact - cast native south credit');
