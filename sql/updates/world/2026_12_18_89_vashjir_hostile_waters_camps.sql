-- Restore the two early underwater offers next to the engineers at Biel'aran Ridge.
INSERT IGNORE INTO `creature_template`
(`entry`,`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,`npcflag`,
 `speed_walk`,`speed_run`,`speed_fly`,`scale`,`baseattacktime`,`unit_class`,`unit_flags`,`unit_flags2`)
SELECT IF(`entry`=40645,920393,920394),`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,2,
       `speed_walk`,`speed_run`,`speed_fly`,`scale`,`baseattacktime`,`unit_class`,`unit_flags`,`unit_flags2`
FROM `creature_template` WHERE `entry` IN(40645,40921);

INSERT IGNORE INTO `creature_template_wdb`
(`Entry`,`Name1`,`Title`,`TypeFlags`,`TypeFlags2`,`Type`,`Family`,`Classification`,
 `Displayid1`,`Displayid2`,`Displayid3`,`Displayid4`,`HpMulti`,`PowerMulti`,`RequiredExpansion`,`VerifiedBuild`)
SELECT IF(`Entry`=40645,920393,920394),`Name1`,`Title`,`TypeFlags`,`TypeFlags2`,`Type`,`Family`,`Classification`,
       `Displayid1`,`Displayid2`,`Displayid3`,`Displayid4`,`HpMulti`,`PowerMulti`,`RequiredExpansion`,`VerifiedBuild`
FROM `creature_template_wdb` WHERE `Entry` IN(40645,40921);

INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 240149,`entry`,0,5144,4966,1,1,-7366.47,3909.87,-233.92,3.76,120 FROM `creature_template` WHERE `entry`=920393
UNION ALL
SELECT 240150,`entry`,0,5144,4966,1,1,-7237.69,4282.84,-274.28,3.76,120 FROM `creature_template` WHERE `entry`=920394;

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
SELECT `id`,25894 FROM `creature` WHERE `guid`=240149 AND `id`=920393 AND `map`=0
UNION ALL
SELECT `id`,25969 FROM `creature` WHERE `guid`=240150 AND `id`=920394 AND `map`=0;

-- Switch only the early offers. The surface actors retain their rescue and Welcome News relations.
DELETE `old` FROM `creature_queststarter` AS `old` JOIN `creature_queststarter` AS `restored`
  ON `old`.`quest`=`restored`.`quest`
WHERE (`old`.`id`=40645 AND `old`.`quest`=25894 AND `restored`.`id`=920393)
   OR (`old`.`id`=40921 AND `old`.`quest`=25969 AND `restored`.`id`=920394);
