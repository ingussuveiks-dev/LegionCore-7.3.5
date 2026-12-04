START TRANSACTION;

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
    VALUES (910939,206724,0,4922,5142,1,1,-3147.94,-5024.9,132.035,-2.86234,0,0,-0.990268,0.139175,300,100,1);

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
    VALUES (910940,47618,0,4922,5142,1,1,-3145.17,-5026.43,131.893,2.25148,300);
UPDATE `creature_template` SET `minlevel`=85,`maxlevel`=85,`unit_flags`=768
    WHERE `entry`=47618 AND `minlevel`=1 AND `maxlevel`=1 AND `unit_flags`=0;
INSERT IGNORE INTO `creature_template_addon` (`entry`,`bytes1`,`bytes2`) VALUES (47618,7,1);

UPDATE `gameobject_loot_template` SET `Chance`=100
    WHERE `Entry`=206724 AND `Item`=63036 AND `QuestRequired`=1 AND `MinCount`=1 AND `MaxCount`=1;

COMMIT;
