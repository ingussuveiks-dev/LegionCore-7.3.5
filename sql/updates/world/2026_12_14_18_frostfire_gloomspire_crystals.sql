-- The cave-mouth image was recorded separately from the Ata'gar camp image in WoD.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`) VALUES
(6720,205,0,'4195',0,'Khadgar image at the Gloomspire entrance');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(23,6720,205,0,0,6,0,67,0,0,0,0,'','Gloomspire image - Horde'),
(23,6720,205,0,0,28,0,34294,0,0,0,0,'','Gloomspire image - the crystals have been destroyed'),
(23,6720,205,0,1,6,0,67,0,0,0,0,'','Gloomspire image - Horde'),
(23,6720,205,0,1,8,0,34294,0,0,0,0,'','Gloomspire image - The Fel Crystals rewarded'),
(23,6720,205,0,1,8,0,34295,0,0,1,0,'','Gloomspire image - the confrontation has not been turned in');
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(146980565,73480,1116,6720,7018,1,1,'4195',7678.79,6290.92,43.1899,3.6675,120);

-- Keep the captured actors as publication points for each accepted quest.
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_gloomspire_crystal_anchor'
WHERE `entry` IN(78635,78652,78653,78656) AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(149036,'spell_frostfire_heart_of_fernus'),(149073,'spell_frostfire_heart_of_fernus');
-- This exact wall is republished with the native model and accepted quest's collision scope.
DELETE FROM `gameobject` WHERE `guid`=126063 AND `id`=229364 AND `map`=1116;

-- 26972 requires focus 1832 for the item's cast. The server-only foci follow the three captured crystal positions.
INSERT IGNORE INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`size`,`data0`,`data1`,`data3`,`VerifiedBuild`) VALUES
(1469820,8,0,'Fel Crystal',1,1832,5,1,0);
INSERT IGNORE INTO `gameobject`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
(146980566,1469820,1116,6720,7018,1,1,7586.24,6177.83,46.9313,3.6099,1,180,255,1),
(146980567,1469820,1116,6720,7018,1,1,7635.52,6210.41,54.5255,5.94873,1,180,255,1),
(146980568,1469820,1116,6720,7018,1,1,7706.94,6227.83,30.5013,5.59706,1,180,255,1);
