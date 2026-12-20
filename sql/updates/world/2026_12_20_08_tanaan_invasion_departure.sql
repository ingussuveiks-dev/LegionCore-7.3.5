-- The shipwright offers the invasion after the first transport is actually collected and turned in.
DELETE FROM `creature_queststarter` WHERE `id`=91242 AND `quest` IN (37889,38435);
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (94429,37889),(95002,38435);
UPDATE `quest_template_addon` SET `PrevQuestID`=39242 WHERE `ID`=37889 AND `PrevQuestID`=38574;
UPDATE `quest_template_addon` SET `PrevQuestID`=39055 WHERE `ID`=38435 AND `PrevQuestID`=38259;

-- Historical objective map pins with native terrain height. The gossip flag belongs only to the embarkation spawns.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`npcflag`)
VALUES
(25394114,91913,1473,6719,7706,1,1,'',2202,420,5.96687,1.52,120,1),
(25394115,89822,1474,6720,7703,1,1,'',5285,5017,5.03045,2.52,120,1);

-- The original choice is menu 18490 / option 0 with broadcast 92740.
UPDATE `creature_template` SET `gossip_menu_id`=18490 WHERE `entry` IN (91913,89822) AND `gossip_menu_id`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,37889,0,0,22,0,1474,0,0,0,0,'','The Horde invasion starts at Frostwall Shipyard'),
(19,0,38435,0,0,22,0,1473,0,0,0,0,'','The Alliance invasion starts at Lunarfall Shipyard'),
(20,0,37889,0,0,22,0,1464,0,0,0,0,'','The Horde invasion is turned in at the Tanaan landing'),
(20,0,38435,0,0,22,0,1464,0,0,0,0,'','The Alliance invasion is turned in at the Tanaan landing'),
(15,18490,0,0,0,22,0,1473,0,0,0,0,'','Yrel departs from Lunarfall Shipyard'),
(15,18490,0,0,0,9,0,38435,0,0,0,0,'','Yrel boards an active Alliance invasion quest'),
(15,18490,0,0,1,22,0,1474,0,0,0,0,'','Draka departs from Frostwall Shipyard'),
(15,18490,0,0,1,9,0,37889,0,0,0,0,'','Draka boards an active Horde invasion quest');

UPDATE `spell_scene` SET `ScriptName`='scene_tanaan_invasion_departure'
WHERE (`MiscValue`,`SceneScriptPackageID`) IN ((1012,1441),(1032,1444)) AND COALESCE(`ScriptName`,'')='';

-- Remove only the obsolete casts and timed port from coastal Roark's invasion acceptance.
DELETE FROM `smart_scripts` WHERE `entryorguid`=91242 AND `source_type`=0 AND `event_type`=19 AND
((`event_param1`=37889 AND (`action_type`,`action_param1`) IN ((85,185994),(85,188862),(85,187413),(80,9124200))) OR
 (`event_param1`=38435 AND (`action_type`,`action_param1`) IN ((85,186011),(85,188712),(85,187403),(80,9124200))));
DELETE FROM `smart_scripts` WHERE `entryorguid`=9124200 AND `source_type`=9 AND `id`=0 AND `action_type`=62 AND `action_param1`=1464;
