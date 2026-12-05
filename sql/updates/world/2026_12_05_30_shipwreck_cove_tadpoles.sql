UPDATE `world_quest_update` SET `AreaID`='7883'
WHERE `QuestID`=46262 AND `VariableID`=13003 AND `Timer`=21600 AND `AreaID`='';

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1701,0,'7466',0,'Save the Tadpoles - Shipwreck Cove assault');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,7503,1701,0,0,60,0,46262,0,0,0,0,'','Save the Tadpoles - active assault rotation'),
       (23,7503,1701,0,0,9,0,46262,0,0,0,0,'','Save the Tadpoles - current assault task');

-- Reconstruct the cages and patrol groups on the accessible Shipwreck Cove shoreline.
-- The three alternate demon templates already share the original 119654 kill credit.
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,
 `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES (25300600,268380,1220,7503,7883,1,1,'7466',6518.72,4491.94,3.45464,0,0,0,0,1,90,255,1),
       (25300601,268380,1220,7503,7883,1,1,'7466',6590.51,4361.9,7.90092,0,0,0,0,1,90,255,1),
       (25300602,268380,1220,7503,7883,1,1,'7466',6634.32,4320.39,11.8895,0,0,0,0,1,90,255,1);

INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (25300600,119654,1220,7503,7883,1,1,'7466',6549.02,4641.65,2.528,0,60),
       (25300601,119673,1220,7503,7883,1,1,'7466',6502.54,4657.15,0.333,0,60),
       (25300602,119677,1220,7503,7883,1,1,'7466',6489.74,4506.27,0.846,0,60),
       (25300603,119701,1220,7503,7883,1,1,'7466',6509.31,4526.43,0.086,0,60),
       (25300604,119654,1220,7503,7883,1,1,'7466',6555.57,4464.62,0.032,0,60),
       (25300605,119673,1220,7503,7883,1,1,'7466',6571.33,4470.87,0.508,0,60),
       (25300606,119677,1220,7503,7883,1,1,'7466',6590.26,4480.55,0.129,0,60),
       (25300607,119701,1220,7503,7883,1,1,'7466',6575.59,4525.47,1.767,0,60),
       (25300608,119654,1220,7503,7883,1,1,'7466',6567.04,4371.71,11.060,0,60),
       (25300609,119673,1220,7503,7883,1,1,'7466',6575.39,4352.23,15.015,0,60),
       (25300610,119677,1220,7503,7883,1,1,'7466',6569.04,4385.4,10.742,0,60),
       (25300611,119701,1220,7503,7883,1,1,'7466',6638.39,4449.46,9.525,0,60),
       (25300612,119654,1220,7503,7883,1,1,'7466',6645.56,4328.71,11.886,0,60),
       (25300613,119673,1220,7503,7883,1,1,'7466',6666.1,4355.32,18.653,0,60),
       (25300614,119677,1220,7503,7883,1,1,'7466',6600.84,4315.63,6.864,0,60),
       (25300615,119701,1220,7503,7883,1,1,'7466',6647.48,4278.77,2.339,0,60);
