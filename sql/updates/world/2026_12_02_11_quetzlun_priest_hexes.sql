-- A genuine hexxing-stick application arms the corresponding priest's defeat.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_quetzlun_hexed_priest'
WHERE `entry` IN (28752,28754,28756) AND `AIName`='SmartAI' AND `ScriptName`='';

-- Remove only the shortcuts that gave credit and despawned the live priest.
DELETE FROM `smart_scripts`
WHERE `entryorguid` IN (28752,28754,28756) AND `source_type`=0 AND
  ((`id`=0 AND `event_type`=8 AND `event_param1`=52250 AND `action_type`=33 AND `action_param1`=`entryorguid`+1) OR
   (`id`=1 AND `event_type`=61 AND `event_param1`=52250 AND `action_type`=41));

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,52251,0,0,31,1,3,28752,0,0,0,'','The original hexxing stick can target High Priest Mu-funu'),
(17,0,52251,0,1,31,1,3,28754,0,0,0,'','The original hexxing stick can target High Priestess Tua-Tua'),
(17,0,52251,0,2,31,1,3,28756,0,0,0,'','The original hexxing stick can target High Priest Hawinni'),
(17,0,52251,0,0,9,0,12674,0,0,0,0,'','The hexxing stick requires the active quest for Mu-funu'),
(17,0,52251,0,1,9,0,12674,0,0,0,0,'','The hexxing stick requires the active quest for Tua-Tua'),
(17,0,52251,0,2,9,0,12674,0,0,0,0,'','The hexxing stick requires the active quest for Hawinni');

INSERT IGNORE INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`comment`)
VALUES
(28752,0,0,'NOOOOOOOOOoooooooo.......!',12,'Mu-funu reacts to Hex of Air'),
(28754,0,0,'FIRE! AHHHHHHHH!',12,'Tua-Tua reacts to Hex of Fire'),
(28756,1,0,'BRRRRRR!',12,'Hawinni reacts to Hex of Frost');

COMMIT;
