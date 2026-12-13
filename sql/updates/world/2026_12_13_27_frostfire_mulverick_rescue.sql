-- The two Mulverick actor templates show the captive and freed versions at the same cage.
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`) VALUES
(6720,201,0,'3407',0,'Mulverick before opening the cage'),
(6720,202,0,'3411',0,'Mulverick after opening the cage');

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,6720,201,0,0,6,0,67,0,0,0,0,'','Horde sees captive Mulverick'),
(23,6720,201,0,0,28,0,33483,0,0,1,0,'','Mulverick''s Plight is still unfinished'),
(23,6720,201,0,0,8,0,33483,0,0,1,0,'','Mulverick''s Plight has not been rewarded'),
(23,6720,202,0,0,6,0,67,0,0,0,0,'','Horde sees freed Mulverick'),
(23,6720,202,0,0,28,0,33483,0,0,0,0,'','Mulverick''s Plight has all required objectives'),
(23,6720,202,0,1,6,0,67,0,0,0,0,'','Horde retains freed Mulverick'),
(23,6720,202,0,1,8,0,33483,0,0,0,0,'','Mulverick''s Plight already rewarded');

UPDATE `creature` SET `PhaseId`='3407' WHERE `guid`=346278 AND `id`=72890 AND `map`=1116 AND `PhaseId`='';

-- Freed Mulverick, Hellscream 6.x creature @CGUID+43352 and @CGUID+16538.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980515,79047,1116,6720,6850,1,1,'3411',6584.72,5625.34,167.111,0,120);

UPDATE `quest_template_addon` SET `PrevQuestID`=33483 WHERE `ID`=34732 AND `PrevQuestID`=0;
