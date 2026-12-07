-- The 26972 outcrop objectives require one ore from each distinct Highmountain source.
START TRANSACTION;

UPDATE `quest_template`
SET `LogTitle`='Rough Leystone Outcropping', `ItemDrop1`=141219
WHERE `ID`=41200 AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_template`
SET `LogTitle`='Coarse Leystone Outcropping', `ItemDrop1`=141220
WHERE `ID`=41201 AND `QuestInfoID`=120 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141219, `Flags2`=1, `Description`='', `VerifiedBuild`=22995
WHERE `ID`=282013 AND `QuestID`=41200 AND `Type`=0 AND `ObjectID`=103578 AND `Amount`=1;

UPDATE `quest_objectives`
SET `Type`=1, `ObjectID`=141220, `Flags2`=1, `Description`='', `VerifiedBuild`=25549
WHERE `ID`=282014 AND `QuestID`=41201 AND `Type`=0 AND `ObjectID`=103578 AND `Amount`=1;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES
    (41200,43200,10874,0,1,0,'7800',0,0),
    (41201,43200,10875,0,1,0,'8122',0,0);

INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
VALUES
    (7503,1709,0,'6337',0,'Rough Leystone Outcropping - Snowblind Mesa'),
    (7503,1710,0,'6338',0,'Coarse Leystone Outcropping - Frosthoof Watch');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7503,1709,0,0,60,0,41200,0,0,0,0,'','Rough Leystone - active rotation'),
    (23,7503,1709,0,0,9,0,41200,0,0,0,0,'','Rough Leystone - accepted task'),
    (23,7503,1710,0,0,60,0,41201,0,0,0,0,'','Coarse Leystone - active rotation'),
    (23,7503,1710,0,0,9,0,41201,0,0,0,0,'','Coarse Leystone - accepted task'),
    (4,247366,141219,0,0,60,0,41200,0,0,0,0,'','Rough Leystone Ore - active mining rotation'),
    (4,247936,141220,0,0,60,0,41201,0,0,0,0,'','Coarse Leystone Ore - active mining rotation');

-- Rough already has the correct ore in loot key 247366. The similar 247340 contains Crude Leystone Ore for 41202.
UPDATE `gameobject_template` SET `name`='Rough Leystone Outcropping', `Data1`=247366
WHERE `entry`=247366 AND `type`=3 AND `Data0`=38 AND `Data1`=0 AND `questItem1`=141219;

-- Coarse's missing template follows the original adjacent personal outcrop templates.
INSERT IGNORE INTO `gameobject_template`
    (`entry`,`type`,`displayId`,`name`,`size`,`faction`,`flags`,`Data0`,`Data1`,`Data4`,`Data5`,`Data18`,`Data30`,`questItem1`,`VerifiedBuild`)
VALUES (247936,3,29856,'Coarse Leystone Outcropping',4.5,94,2113540,38,247936,1,1,110,247936,141220,0);

INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (247936,141220,0,0,100,1,1,0,1,1,'Frosthoof Watch - Coarse Leystone Ore');

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25310218,247366,1220,7503,7800,1,1,'6337',3700,3722,950.15,0,0,0,0,1,60,255,1),
    (25310219,247936,1220,7503,8122,1,1,'6338',3341,4199,1308.74,0,0,0,0,1,60,255,1);

COMMIT;
