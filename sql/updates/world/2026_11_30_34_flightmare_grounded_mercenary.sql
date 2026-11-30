START TRANSACTION;

-- Retain the original hook-hit SmartAI death event and its vehicle seat.
UPDATE `creature_template`
SET `ScriptName`='npc_barrens_flightmare_gryphon'
WHERE `entry`=37978 AND `VehicleId`=613 AND `AIName`='SmartAI' AND `ScriptName`='';

-- The original Stormhammer and Kick rows belong to the dismounted rider.
UPDATE `creature_template`
SET `AIName`='SmartAI'
WHERE `entry`=37977 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`='';

-- Check the actual item user and explicit target in the ordinary cast path.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,70885,0,0,9,0,24631,0,0,0,0,'','Hook Shot - Flightmare incomplete'),
(17,0,70885,0,0,31,1,3,37978,0,0,0,'','Hook Shot - Triumph War Gryphon');

COMMIT;
