-- The Horde quest starts at the fallen soldier near Shagor's cave at 56.10, 43.76.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (146980475,81195,1116,6755,7065,1,1,'',3267.33,6124.66,10.93,0,120);

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (19,0,35101,0,0,6,0,67,0,0,0,0,'','Terror of Nagrand: Fallen Horde Soldier offers the Horde quest');
