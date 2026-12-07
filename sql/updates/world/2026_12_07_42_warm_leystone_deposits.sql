-- The native 26972 objective and area group already describe ten Warm Leystone Ore.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Warm Leystone Deposits', `ItemDrop1`=141237
WHERE `ID`=41205 AND `QuestInfoID`=120 AND `AreaGroupID`=4782
    AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41205,43200,10879,0,1,0,'7790 7806 8096',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES (7503,1712,0,'6340',0,'Warm Leystone Deposits - Neltharion\'s Vault');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1712,0,0,60,0,41205,0,0,0,0,'','Warm Leystone Deposits - active rotation'),
    (23,7503,1712,0,0,9,0,41205,0,0,0,0,'','Warm Leystone Deposits - accepted mining task'),
    (4,247905,141237,0,0,60,0,41205,0,0,0,0,'','Warm Leystone Ore - active mining rotation');

-- Restore the missing object using the adjacent native personal mining templates.
INSERT IGNORE INTO `gameobject_template`
    (`entry`,`type`,`displayId`,`name`,`size`,`faction`,`flags`,`Data0`,`Data1`,`Data4`,`Data5`,`Data18`,`Data30`,`questItem1`,`VerifiedBuild`)
VALUES (247905,3,29856,'Warm Leystone Deposit',4.5,94,2113540,38,247905,1,1,110,69030,141237,0);

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (247905,141237,0,0,100,1,1,0,1,1,'Neltharion\'s Vault - Warm Leystone Ore');

-- Dry, connected native cave floor on the approach from Obsidian Overlook and through the Vault.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310226,247905,1220,7503,8096,1,1,'6340',3085,4255,661.614,0,0,0,0,1,60,255,1),
    (25310227,247905,1220,7503,8096,1,1,'6340',3145,4255,678.386,0,0,0,0,1,60,255,1),
    (25310228,247905,1220,7503,8096,1,1,'6340',3195,4225,676.379,0,0,0,0,1,60,255,1),
    (25310229,247905,1220,7503,7806,1,1,'6340',3335,4295,702.881,0,0,0,0,1,60,255,1),
    (25310230,247905,1220,7503,7806,1,1,'6340',3375,4305,704.805,0,0,0,0,1,60,255,1),
    (25310231,247905,1220,7503,7806,1,1,'6340',3435,4325,703.336,0,0,0,0,1,60,255,1),
    (25310232,247905,1220,7503,7806,1,1,'6340',3495,4335,701.145,0,0,0,0,1,60,255,1),
    (25310233,247905,1220,7503,7806,1,1,'6340',3535,4335,700.423,0,0,0,0,1,60,255,1),
    (25310234,247905,1220,7503,7806,1,1,'6340',3555,4345,667.528,0,0,0,0,1,60,255,1),
    (25310235,247905,1220,7503,7806,1,1,'6340',3595,4355,663.603,0,0,0,0,1,60,255,1);

COMMIT;
