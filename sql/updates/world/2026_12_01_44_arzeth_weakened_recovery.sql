-- Keep the existing staff hit and the original kill objective.
START TRANSACTION;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,35460,0,0,31,1,3,19354,0,0,0,'','Fury of the Dreghood Elders - Arzeth the Merciless target'),
(17,0,35460,0,0,9,0,10369,0,0,0,0,'','Fury of the Dreghood Elders - active Arzeth quest'),
(22,1,19354,0,0,31,1,3,19354,0,0,0,'','Mortal Strike - unweakened Arzeth only'),
(22,2,19354,0,0,31,1,3,19354,0,0,0,'','Shadow Bolt Volley - unweakened Arzeth only'),
(22,5,19354,0,0,31,1,3,20680,0,0,0,'','Idle recovery applies to Arzeth the Powerless'),
(22,5,19354,0,0,1,1,35460,1,0,1,0,'','Idle recovery waits for the staff aura to expire');

UPDATE `smart_scripts`
SET `event_flags`=`event_flags` & ~1,`action_param3`=1
WHERE `entryorguid`=19354 AND `source_type`=0 AND `id`=2
  AND `event_type`=8 AND `event_param1`=35460 AND `action_type`=36 AND `action_param1`=20680;

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,
 `event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
(19354,0,3,0,'',7,0,100,0,0,0,0,0,36,19354,1,1,'Arzeth - On Evade - Restore original template'),
(19354,0,4,0,'',1,0,100,0,250,250,250,250,36,19354,1,1,'Arzeth - Out of Combat - Restore original template after Fury expires');

COMMIT;
