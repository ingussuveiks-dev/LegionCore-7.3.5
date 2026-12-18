-- The spear chooses a nearby living Fathom-Stalker through both native effects.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceGroup`=0 AND `SourceEntry`=75342
 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=1
 AND `ConditionValue1`=3 AND `ConditionValue2`=40174 AND `ConditionValue3`=0 AND `NegativeCondition`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,3,75342,0,0,31,0,3,40174,0,0,0,'','Toshe spear chooses a fleeing Zin''jatar Fathom-Stalker'),
(13,3,75342,0,0,36,0,0,0,0,0,0,'','Toshe spear ignores defeated fleeing stalkers'),
(17,0,75342,0,0,9,0,25221,0,0,0,0,'','Toshe spear requires active Rundown');

-- Restore the later Toshe placement (TDB 735.00 spawn 342234) and a spread of the original pursuit targets.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`spawndist`,`MovementType`) VALUES
(299165,39877,0,5144,5008,1,1,-5825.9,4097.08,-244.258,2.54818,120,0,0),
(299166,40174,0,5144,4961,1,1,-5816.53,4120.74,-241.075,2.63607,120,6,1),
(299167,40174,0,5144,5008,1,1,-5742.93,4047.18,-212.579,3.02367,120,6,1),
(299168,40174,0,5144,5008,1,1,-5817.81,3827.15,-243.611,3.81775,120,6,1),
(299169,40174,0,5144,5008,1,1,-5641.85,4086.95,-197.644,3.36388,120,6,1),
(299170,40174,0,5144,5008,1,1,-5683.21,3844.63,-209.3,3.35874,120,6,1),
(299171,40174,0,5144,5008,1,1,-5692.84,4132.64,-240.44,3.29428,120,6,1),
(299172,40174,0,5144,5008,1,1,-5550.83,3936.29,-162.095,3.79239,120,6,1),
(299173,40174,0,5144,5008,1,1,-5548.21,4170.1,-202.018,3.23869,120,6,1),
(299174,40174,0,5144,5008,1,1,-5570.64,4011.74,-182.48,3.98753,120,6,1),
(299175,40174,0,5144,5008,1,1,-5471.4,3975.86,-133.08,3.48182,120,6,1),
(299176,40174,0,5144,5008,1,1,-5458.88,4059.7,-127.228,3.62264,120,6,1),
(299177,40174,0,5144,5008,1,1,-5478.41,4193.13,-174.144,3.57538,120,6,1),
(299178,40174,0,5144,5008,1,1,-5369.7,4055.69,-105.868,4.1426,120,6,1),
(299179,40174,0,5144,5008,1,1,-5377.65,4214.1,-131.464,2.94152,120,6,1),
(299180,40174,0,5144,5008,1,1,-5420.84,3994.14,-108.166,3.59027,120,6,1),
(299181,40174,0,5144,5008,1,1,-5292.95,4108.64,-67.9654,3.3104,120,6,1),
(299182,40174,0,5144,5008,1,1,-5315.82,4065.91,-96.0573,2.72364,120,6,1),
(299183,40174,0,5144,5008,1,1,-5279.45,4199.06,-113.185,3.0332,120,6,1);

-- Use the archived two-minute respawn at the ten existing locations as well.
UPDATE `creature` SET `spawntimesecs`=120,`spawndist`=6,`MovementType`=1
 WHERE `id`=40174 AND `map`=0 AND `areaId`=5008 AND `spawntimesecs`=600
 AND `guid` IN (160635,160636,160637,160638,160639,160640,160641,160642,160643,160645);
