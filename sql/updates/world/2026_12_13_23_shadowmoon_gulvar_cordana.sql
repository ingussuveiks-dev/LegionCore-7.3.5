-- Cordana's WoD quest-run position agrees with the 33135 and 33269 turn-in markers.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980479,72637,1116,6719,6796,1,1,'',1511.97,308.207,66.7738,1.11596,120);

-- Cordana and Khadgar offer alternative starts for the same twenty-orc objective.
UPDATE `quest_template` SET `AllowableRaces`=824181837 WHERE `ID`=33269 AND `AllowableRaces`=18446744073709551615;
UPDATE `quest_template_addon` SET `ExclusiveGroup`=33135 WHERE `ID` IN (33135,33269) AND `ExclusiveGroup`=0;
