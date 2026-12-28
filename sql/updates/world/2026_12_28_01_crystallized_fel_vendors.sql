-- The original Tanaan quartermaster also meets Alliance players in Lion's Watch.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES (14640045,95424,1464,6723,7522,1,1,'',3853.3,-1328.4,90.92,2.15,300);

-- Extended cost 5953 is the existing 1250 Valor price used by Krisek.
INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`incrtime`,`ExtendedCost`,`money`,`type`)
VALUES (86949,0,127785,0,0,5953,0,1);

-- Apply the faction's earned ring ceremony to both the vendor list and purchase.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(25,86949,127785,0,0,6,0,469,0,0,0,0,'','Zooti Crystallized Fel: Alliance'),
(25,86949,127785,0,0,8,0,37839,0,0,0,0,'','Zooti Crystallized Fel: Light Be With You rewarded'),
(25,86949,127785,0,1,6,0,67,0,0,0,0,'','Zooti Crystallized Fel: Horde'),
(25,86949,127785,0,1,8,0,37840,0,0,0,0,'','Zooti Crystallized Fel: Draenor''s Blessing rewarded'),
(25,95424,127785,0,0,6,0,469,0,0,0,0,'','Krisek Crystallized Fel: Alliance'),
(25,95424,127785,0,0,8,0,37839,0,0,0,0,'','Krisek Crystallized Fel: Light Be With You rewarded'),
(25,95424,127785,0,1,6,0,67,0,0,0,0,'','Krisek Crystallized Fel: Horde'),
(25,95424,127785,0,1,8,0,37840,0,0,0,0,'','Krisek Crystallized Fel: Draenor''s Blessing rewarded');
