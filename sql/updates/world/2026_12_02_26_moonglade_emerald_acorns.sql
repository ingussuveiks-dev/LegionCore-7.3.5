START TRANSACTION;
-- Fitful Dream (57413) already places the accepted player into the original phase.
-- Restore the eight Emerald Acorns in the Shrine of Remulos, using the existing quest loot.
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(480330, 192676, 1, 493, 2362, 1, 2, 7820.66, -2244.36, 463.302, 1.76278, 0, 0, 0.771625, 0.636078, 120, 255, 1),
(480331, 192676, 1, 493, 2362, 1, 2, 7812.99, -2158.31, 478.524, 1.0472, 0, 0, 0.5, 0.866025, 120, 255, 1),
(480332, 192676, 1, 493, 2362, 1, 2, 7819.75, -2130.67, 487.305, -2.56563, 0, 0, -0.958819, 0.284017, 120, 255, 1),
(480333, 192676, 1, 493, 2362, 1, 2, 7853.05, -2180.57, 477.609, -0.314158, 0, 0, -0.156434, 0.987688, 120, 255, 1),
(480334, 192676, 1, 493, 2362, 1, 2, 7861.47, -2227.77, 465.81, 2.65289, 0, 0, 0.970294, 0.241927, 120, 255, 1),
(480335, 192676, 1, 493, 2362, 1, 2, 7870.76, -2124.23, 489.407, -0.575957, 0, 0, -0.284015, 0.95882, 120, 255, 1),
(480336, 192676, 1, 493, 2362, 1, 2, 7889.84, -2165.81, 483.64, -1.58825, 0, 0, -0.713251, 0.700909, 120, 255, 1),
(480337, 192676, 1, 493, 2362, 1, 2, 7901.09, -2199.59, 483.264, -0.820303, 0, 0, -0.398748, 0.91706, 120, 255, 1)
ON DUPLICATE KEY UPDATE `guid`=`guid`;

-- Remulos supplies the quest item on acceptance, immediately making the delivery COMPLETE.
-- Preserve the existing active/rewarded cases and also accept the ordinary completed quest.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,32788,57539,0,3,28,0,13075,0,0,0,0,'','Return from Moonglade - The Boon of Remulos complete')
ON DUPLICATE KEY UPDATE `SourceGroup`=`SourceGroup`;
COMMIT;
