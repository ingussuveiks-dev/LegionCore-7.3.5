-- The two faction patrons occupy the same Khadgar's Tower mine station in the WoD quest archive.
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`) VALUES
(6662,201,0,'4191',0,'Talador crystal mine - Alliance patron'),
(6662,202,0,'4192',0,'Talador crystal mine - Horde patron');

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,6662,201,0,0,6,0,469,0,0,0,0,'','Alliance sees Archmage Elandra at the mine station'),
(23,6662,202,0,0,6,0,67,0,0,0,0,'','Horde sees Manduil Skycaller at the mine station');

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980514,78513,1116,6662,6986,1,1,'4191',2421.34,2753.98,115.274,5.37271,120);

UPDATE `creature` SET `PhaseId`='4192' WHERE `guid`=330546 AND `id`=78515 AND `map`=1116 AND `PhaseId`='';
