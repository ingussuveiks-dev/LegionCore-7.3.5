-- Bitter Reaches phase masks for the existing airborne and landed Azuregos spawns.
INSERT INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`)
VALUES
    (16,21,131073,'',0,0,0,0,'Bitter Reaches - Azuregos airborne before Fade to Black reward'),
    (16,22,262145,'',0,0,0,0,'Bitter Reaches - Azuregos landed after Fade to Black reward')
ON DUPLICATE KEY UPDATE `comment` = `phase_definitions`.`comment`;

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
     `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,16,21,0,0,23,0,2497,0,0,0,0,'','Azuregos airborne - Bitter Reaches'),
    (23,16,21,0,0,8,0,24467,0,0,1,0,'','Azuregos airborne - before Fade to Black reward'),
    (23,16,22,0,0,23,0,2497,0,0,0,0,'','Azuregos landed - Bitter Reaches'),
    (23,16,22,0,0,8,0,24467,0,0,0,0,'','Azuregos landed - after Fade to Black reward')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

UPDATE `creature` SET `phaseMask` = 131072
WHERE `guid` = 388321 AND `id` = 36676 AND `map` = 1 AND `zoneId` = 16 AND `areaId` = 2497 AND `phaseMask` = 1 AND `phaseId` = '';

UPDATE `creature` SET `phaseMask` = 262144
WHERE `guid` = 146769857 AND `id` = 366760 AND `map` = 1 AND `zoneId` = 16 AND `areaId` = 2497 AND `phaseMask` = 1 AND `phaseId` = '';

-- The original high-altitude appearance is part of the story before the landed offer.
SET @farewell_landed_offer := EXISTS (
    SELECT 1 FROM `creature` AS `landed`
    JOIN `creature_queststarter` AS `landed_offer` ON `landed_offer`.`id` = `landed`.`id` AND `landed_offer`.`quest` = 14392
    WHERE `landed`.`guid` = 146769857 AND `landed`.`id` = 366760 AND `landed`.`map` = 1 AND `landed`.`phaseMask` = 262144
);

DELETE `airborne_offer` FROM `creature_queststarter` AS `airborne_offer`
JOIN `creature` AS `airborne` ON `airborne`.`guid` = 388321 AND `airborne`.`id` = `airborne_offer`.`id`
  AND `airborne`.`map` = 1 AND `airborne`.`phaseMask` = 131072
WHERE `airborne_offer`.`id` = 36676 AND `airborne_offer`.`quest` = 14392 AND @farewell_landed_offer;
