-- Restore Khadgar outside Bladefury's Command and his infiltration offer.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (25394103,90233,1116,6662,7391,1,1,'',4164,1814,121.87,3.083,120);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (90233,37837);
