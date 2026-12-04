START TRANSACTION;

-- Restore the spear that offers the quest and the separate lootable spears.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
    (910947,227504,1116,6720,6994,1,1,5620.4,2361.5,191.585,0,0,0,0,1,300,100,1),
    (910948,230858,1116,6720,6994,1,1,5612,2355,191.244,0,0,0,0,1,300,100,1),
    (910949,230858,1116,6720,6994,1,1,5591,2345,190.461,0,0,0,0,1,300,100,1),
    (910950,230858,1116,6720,6994,1,1,5576,2368,181.872,0,0,0,0,1,300,100,1),
    (910951,230858,1116,6720,6994,1,1,5563,2377,177.191,0,0,0,0,1,300,100,1),
    (910952,230858,1116,6720,6994,1,1,5536,2349,177.546,0,0,0,0,1,300,100,1),
    (910953,230858,1116,6720,6994,1,1,5516,2381,160.505,0,0,0,0,1,300,100,1),
    (910954,230858,1116,6720,6994,1,1,5492,2339,151.875,0,0,0,0,1,300,100,1),
    (910955,230858,1116,6720,6994,1,1,5476,2368,150.370,0,0,0,0,1,300,100,1);

UPDATE `gameobject_template` SET `name`='Barbed Thunderlord Spear'
    WHERE `entry` IN (227504,230858) AND `name`='Toothed spear of the Thunderclan';

-- The map-object and Scout Ruk'Gan offers are variants of the same handoff.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=34069 WHERE `ID` IN (34069,34093) AND `ExclusiveGroup`=0;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,34070,0,0,8,0,34069,0,0,0,0,'','At the End of Your Rope: spear offer rewarded'),
    (19,0,34070,0,0,8,0,34067,0,0,0,0,'','At the End of Your Rope: dropped coil route rewarded'),
    (19,0,34070,0,1,8,0,34069,0,0,0,0,'','At the End of Your Rope: spear offer rewarded'),
    (19,0,34070,0,1,8,0,34264,0,0,0,0,'','At the End of Your Rope: scout coil route rewarded'),
    (19,0,34070,0,2,8,0,34093,0,0,0,0,'','At the End of Your Rope: scout spear offer rewarded'),
    (19,0,34070,0,2,8,0,34067,0,0,0,0,'','At the End of Your Rope: dropped coil route rewarded'),
    (19,0,34070,0,3,8,0,34093,0,0,0,0,'','At the End of Your Rope: scout spear offer rewarded'),
    (19,0,34070,0,3,8,0,34264,0,0,0,0,'','At the End of Your Rope: scout coil route rewarded');

COMMIT;
