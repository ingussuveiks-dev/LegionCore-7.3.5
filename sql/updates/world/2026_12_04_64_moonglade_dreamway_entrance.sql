-- Pair the Dreamway return portal with the Moonglade entrance. Reuse the existing 7.3.5 portal and teleport.
INSERT INTO `eventobject_template` (`entry`,`name`,`radius`,`SpellID`,`WorldSafeLocID`,`Flags`,`ScriptName`)
VALUES (2609,'Moonglade - Emerald Dreamway entrance',3,200083,0,0,'eventobject_moonglade_dreamway')
ON DUPLICATE KEY UPDATE `entry`=`eventobject_template`.`entry`;

INSERT INTO `eventobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`)
VALUES (410393,2609,1,493,2363,1,1,'5931',7564.84,-2948.61,466.682,1.5)
ON DUPLICATE KEY UPDATE `guid`=`eventobject`.`guid`;

INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES (202611276,248778,1,493,2363,1,1,'5931',7564.84,-2948.61,466.682,1.5,0.68163876,0.73168887,7200,255,1)
ON DUPLICATE KEY UPDATE `guid`=`gameobject`.`guid`;
