-- Restore the two original Fuel Sampling Stations and their manual completion event.
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,
 `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(240192,203461,0,5145,4976,1,1,-6873.99,5958.76,-766.353,5.41052,0,0,0.422619,-0.906308,120,255,1),
(240193,203461,0,5145,4975,1,1,-6547.48,6134.98,-669.737,0.610863,0,0,0.300705,0.953717,120,255,1);

UPDATE `gameobject_template` SET `ScriptName`='go_vashjir_fuel_station'
WHERE `entry`=203461 AND `type`=2 AND `Data3`=11586 AND `ScriptName`='';

UPDATE `quest_template_addon` SET `SpecialFlags`=`SpecialFlags` | 2 WHERE `ID` IN (26106,26126);
