-- The cave actors use their recorded WoD world spawns as personal encounter anchors.
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_gloomspire_confrontation'
WHERE `entry` IN (74749,75933) AND `ScriptName`='';

UPDATE `creature_text` SET `GroupID`=10 WHERE `CreatureID`=74749 AND `BroadcastTextId`=77126;
UPDATE `creature_text` SET `GroupID`=11 WHERE `CreatureID`=74749 AND `BroadcastTextId`=76042;
UPDATE `creature_text` SET `GroupID`=12 WHERE `CreatureID`=74749 AND `BroadcastTextId`=77127;
UPDATE `creature_text` SET `GroupID`=13 WHERE `CreatureID`=74749 AND `BroadcastTextId`=77130;
UPDATE `creature_text` SET `GroupID`=14 WHERE `CreatureID`=74749 AND `BroadcastTextId`=75991;
UPDATE `creature_text` SET `GroupID`=15 WHERE `CreatureID`=74749 AND `BroadcastTextId`=76045;
UPDATE `creature_text` SET `GroupID`=16 WHERE `CreatureID`=74749 AND `BroadcastTextId`=75974;
UPDATE `creature_text` SET `GroupID`=10 WHERE `CreatureID`=75933 AND `BroadcastTextId`=77132;
UPDATE `creature_text` SET `GroupID`=11 WHERE `CreatureID`=75933 AND `BroadcastTextId`=77125;

-- Original Gloomspire portal entrance recovered from the WoD world archive.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`) VALUES
(6720,206,0,'4196',0,'Gloomspire return portal after the confrontation');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,6720,206,0,0,6,0,67,0,0,0,0,'','Gloomspire portal - Horde'),
(23,6720,206,0,0,28,0,34295,0,0,0,0,'','Gloomspire portal - the confrontation is complete'),
(17,0,158981,0,0,28,0,34295,0,0,0,0,'','Portal to Trombar requires its completed cave quest');
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(146980573,229408,1116,6720,7018,1,1,'4196',7671.53,6290.86,42.967,1.82352,0.7906,0.6123,180,255,1);
-- Throm'var arrival uses Khadgar's matching camp location as its landing reference.
INSERT IGNORE INTO `spell_target_position` VALUES (158981,1116,7790.77,5566.14,111.382,5.90189);
