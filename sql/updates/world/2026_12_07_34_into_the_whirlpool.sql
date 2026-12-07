-- QuestV2CliTask 41271 uses world state 10937. The 735.00 objective is eight Albino Barracuda.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Into the Whirlpool'
WHERE `ID`=41271 AND (`LogTitle` IS NULL OR `LogTitle`='Island Fishing');

UPDATE `quest_objectives`
SET `ObjectID`=139279,`Amount`=8,`Flags2`=1,`VerifiedBuild`=25549
WHERE `ID`=282151 AND `QuestID`=41271 AND `Type`=1 AND `ObjectID`=134569 AND `Amount`=10;

-- A two-fish catch at seven can leave one extra. Include the exclusive quest catch in native cleanup.
UPDATE `quest_template`
SET `ItemDrop1`=139279
WHERE `ID`=41271 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41271,43200,10937,0,1,0,'8331',0,0);

-- This unassigned 26972 phase displays the exterior vortex and the shared schools during the rotation.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7558,1703,0,'6331',0,'Into the Whirlpool - active fishing rotation');

-- The exterior quest pin and the interior fishing polygon come from the 24330 quest POI.
-- Heights are the extracted ocean and Heyman's End WMO water surfaces.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310151,246318,1220,7558,7558,1,1,'6331',2672,7927,0,0,0,0,0,1,60,255,1),
    (25310152,246318,1220,7558,8331,1,1,'',2912,8241,-73.0161,0,0,0,0,1,60,255,1),
    (25310153,251950,1220,7558,8331,1,1,'6331',2921,8246,-73.0161,0,0,0,0,1,45,255,1),
    (25310154,251950,1220,7558,8331,1,1,'6331',2930,8250,-73.0161,0,0,0,0,1,45,255,1),
    (25310155,251950,1220,7558,8331,1,1,'6331',2952,8244,-73.0161,0,0,0,0,1,45,255,1);

INSERT IGNORE INTO `eventobject_template` (`entry`,`name`,`radius`,`SpellID`,`WorldSafeLocID`,`Flags`,`ScriptName`)
VALUES (2610,'Enter Heyman''s End',2.75,0,0,0,'SmartEventObject'),
       (2611,'Leave Heyman''s End',2.75,0,0,0,'SmartEventObject');

INSERT IGNORE INTO `eventobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`)
VALUES (410400,2610,1220,7558,7558,1,1,'',2672,7927,-1.7,0),
       (410401,2611,1220,7558,8331,1,1,'',2912,8241,-73.55,0);

-- The cave exit stays accessible after the rotation ends, including after relogging inside.
INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`event_param1`,
     `action_type`,`action_param1`,`target_type`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`)
VALUES
    (2610,13,0,0,89,100,2610,62,1220,7,2936,8228,-71.7,1.57,'Heyman''s End - Enter from Gloaming Reef'),
    (2611,13,0,0,89,100,2611,62,1220,7,2672,7918,0,0,'Heyman''s End - Return to Gloaming Reef');

-- The original school's alternate loot ID is empty. Preserve the existing bait and its conditions.
UPDATE `gameobject_template`
SET `Data1`=251950
WHERE `entry`=251950 AND `type`=25 AND `Data1`=65093;

UPDATE `gameobject_loot_template`
SET `QuestRequired`=1,`MinCount`=1,`MaxCount`=2
WHERE `Entry`=251950 AND `Item`=139279 AND `Reference`=0 AND `Currency`=0;

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
SELECT 251950,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,'Ordinary cave fishing after the quest'
FROM `gameobject_loot_template` WHERE `Entry`=246493 AND `Item`=124112;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7558,1703,0,0,60,0,41271,0,0,0,0,'','Into the Whirlpool - show fishing phase during rotation'),
    (22,1,2610,13,0,60,0,41271,0,0,0,0,'','Into the Whirlpool - entrance requires its active rotation'),
    (22,1,2610,13,0,46,0,0,0,0,0,0,'','Into the Whirlpool - entrance requires swimming'),
    (4,251950,139279,0,0,60,0,41271,0,0,0,0,'','Albino Barracuda - active fishing rotation'),
    (4,251950,124112,0,0,9,0,41271,0,0,1,0,'','Into the Whirlpool - ordinary fish outside the active quest log'),
    (3,7558,139279,0,0,23,0,8331,0,0,0,0,'','Albino Barracuda - Heyman''s End only'),
    (3,7558,139279,0,0,9,0,41271,0,0,0,0,'','Albino Barracuda - current fishing task'),
    (3,7558,139279,0,0,60,0,41271,0,0,0,0,'','Albino Barracuda - active fishing rotation');

-- Use the native world task's skill threshold as the base for fishing in the cave.
INSERT IGNORE INTO `skill_fishing_base_level` (`entry`,`skill`) VALUES (8331,75);

COMMIT;
