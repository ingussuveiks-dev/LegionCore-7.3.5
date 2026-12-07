-- The 26972 task locates six Crude Leystone Ore in the original Stonecrown area group.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Crude Leystone Seams', `ItemDrop1`=141221
WHERE `ID`=41202 AND `QuestInfoID`=120 AND `AreaGroupID`=4590
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives` SET `Flags2`=1, `VerifiedBuild`=23911
WHERE `ID`=282015 AND `QuestID`=41202 AND `Type`=1 AND `ObjectID`=141221 AND `Amount`=6
    AND `Flags2`=0 AND `VerifiedBuild`=22267;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41202,43200,10876,0,1,0,'8019',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1711,0,'6339',0,'Crude Leystone Seams - Stonecrown Cavern');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1711,0,0,60,0,41202,0,0,0,0,'','Crude Leystone Seams - active rotation'),
    (23,7503,1711,0,0,9,0,41202,0,0,0,0,'','Crude Leystone Seams - accepted mining task'),
    (4,247340,141221,0,0,60,0,41202,0,0,0,0,'','Crude Leystone Ore - active mining rotation');

-- Preserve the existing model, Mining lock, original personal loot and existing ore loot row.
UPDATE `gameobject_template` SET `Data1`=247340, `questItem1`=141221
WHERE `entry`=247340 AND `type`=3 AND `Data0`=38 AND `Data1`=0 AND `questItem1`=0;

-- Six independent walkable points along the entrance-connected native WMO 10010 floor.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310220,247340,1220,7503,8019,1,1,'6339',2710,3698,1353,0,0,0,0,1,60,255,1),
    (25310221,247340,1220,7503,8019,1,1,'6339',2654,3666,1359.09,0,0,0,0,1,60,255,1),
    (25310222,247340,1220,7503,8019,1,1,'6339',2630,3642,1348.05,0,0,0,0,1,60,255,1),
    (25310223,247340,1220,7503,8019,1,1,'6339',2590,3642,1350.83,0,0,0,0,1,60,255,1),
    (25310224,247340,1220,7503,8019,1,1,'6339',2550,3610,1363.17,0,0,0,0,1,60,255,1),
    (25310225,247340,1220,7503,8019,1,1,'6339',2542,3586,1365.79,0,0,0,0,1,60,255,1);

COMMIT;
