-- The hatchling at Veil Terokk is separate from the Baby Bird receiver at Skettis.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980476,85320,1116,6722,7036,1,1,'6474',-462.35,1881.94,42.12,0,120);

UPDATE `quest_template_addon` SET `PrevQuestID`=34886 WHERE `ID`=34898 AND `PrevQuestID`=0;
