START TRANSACTION;

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
    (910941,205884,1,5034,5431,1,1,-9120.21,-1523.47,-166.919,-1.67551,0,0,-0.743144,0.669132,300,100,1),
    (910942,205886,1,5034,5431,1,1,-9186.67,-1693.73,-167.893,0,0,0,0,1,300,100,1),
    (910943,205887,1,5034,5431,1,1,-9377.57,-1599.99,-167.962,0,0,0,0,1,300,100,1);

DELETE FROM `gameobject_loot_template`
    WHERE `Entry`=34757 AND `Item` IN (61975,61976,61977) AND `QuestRequired`=1 AND `MinCount`=1 AND `MaxCount`=1;
UPDATE `gameobject_loot_template` SET `Chance`=100
    WHERE (`Entry`,`Item`) IN ((34757,61044),(34758,61975),(34759,61977),(34760,61976))
        AND `QuestRequired`=1 AND `MinCount`=1 AND `MaxCount`=1;

COMMIT;
