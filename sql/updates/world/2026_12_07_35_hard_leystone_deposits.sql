-- The 26972 task and the 735.00 objective identify 10 Hard Leystone Ore.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Hard Leystone Deposits', `ItemDrop1`=141222
WHERE `ID`=41204 AND `QuestInfoID`=120 AND `AreaGroupID`=4590
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141222, `Flags2`=1, `Description`='', `VerifiedBuild`=22995
WHERE `ID`=282019 AND `QuestID`=41204 AND `Type`=0 AND `ObjectID`=103565 AND `Amount`=10;

-- Match the existing gathering rotation length and retain the original Stonecrown area group.
INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41204,43200,10878,0,1,0,'8019',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1704,0,'6332',0,'Hard Leystone Deposits - Stonecrown Cavern');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1704,0,0,60,0,41204,0,0,0,0,'','Hard Leystone Deposits - active rotation'),
    (23,7503,1704,0,0,9,0,41204,0,0,0,0,'','Hard Leystone Deposits - accepted mining task'),
    (4,247352,141222,0,0,60,0,41204,0,0,0,0,'','Hard Leystone Ore - active mining rotation');

-- Original gatherable template 247352 uses Mining lock 38 and its own empty loot key.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (247352,141222,0,0,100,1,1,0,1,1,'Stonecrown Cavern - Hard Leystone Ore');

-- Walkable native terrain inside the quest polygon, WMO 10010. Keep shared mining deposits.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310160,247352,1220,7503,8019,1,1,'6332',2702,3674,1353.65,0,0,0,0,1,60,255,1),
    (25310161,247352,1220,7503,8019,1,1,'6332',2702,3666,1354.42,0,0,0,0,1,60,255,1),
    (25310162,247352,1220,7503,8019,1,1,'6332',2662,3658,1355.85,0,0,0,0,1,60,255,1),
    (25310163,247352,1220,7503,8019,1,1,'6332',2638,3658,1352.34,0,0,0,0,1,60,255,1),
    (25310164,247352,1220,7503,8019,1,1,'6332',2614,3642,1349.35,0,0,0,0,1,60,255,1),
    (25310165,247352,1220,7503,8019,1,1,'6332',2606,3618,1318.58,0,0,0,0,1,60,255,1),
    (25310166,247352,1220,7503,8019,1,1,'6332',2574,3658,1352.52,0,0,0,0,1,60,255,1),
    (25310167,247352,1220,7503,8019,1,1,'6332',2542,3642,1348.31,0,0,0,0,1,60,255,1),
    (25310168,247352,1220,7503,8019,1,1,'6332',2542,3570,1353.06,0,0,0,0,1,60,255,1),
    (25310169,247352,1220,7503,8019,1,1,'6332',2606,3562,1356.62,0,0,0,0,1,60,255,1);

COMMIT;
