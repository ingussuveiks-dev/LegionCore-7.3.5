START TRANSACTION;

-- Reliquary table in the Legion quest POI room. The original book placement is missing.
INSERT INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
     `spawntimesecs`,`animprogress`,`state`)
SELECT 25190040,214101,1007,6066,6066,262,1,'',172.0,4.0,120.377,0.0,0,0,0,1,120,255,1
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `id`=214101 AND `map`=1007)
  AND EXISTS (SELECT 1 FROM `quest_objectives` WHERE `ID`=268583 AND `QuestID`=31440 AND `ObjectID`=214101);

UPDATE `gameobject_template`
SET `Data1`=31440,`ScriptName`='go_scholomance_quest_tome'
WHERE `entry` IN (214101,214105,214106,214107) AND `type`=10 AND `Data0`=93 AND `ScriptName`='' AND `AiName`=''
  AND ((`entry`=214107 AND `Data1`=214107) OR (`entry`<>214107 AND `Data1`=0));

-- Regular Scholomance doors, books, furniture and alchemy objects are not Midsummer spawns.
DELETE `link` FROM `game_event_gameobject` AS `link`
JOIN `game_event` AS `festival` ON `festival`.`eventEntry`=`link`.`eventEntry`
JOIN `gameobject` AS `spawn` ON `spawn`.`guid`=`link`.`guid`
WHERE `link`.`eventEntry`=1 AND `festival`.`description`='Midsummer Fire Festival'
  AND `spawn`.`map`=1007 AND `spawn`.`spawnMask`=262
  AND (`spawn`.`guid`,`spawn`.`id`) IN (
      (72196,211262),(72198,210771),(72202,214178),(72204,211260),(72205,210789),
      (72208,210786),(72210,210787),(72212,211648),(72213,211648),(72214,211648),
      (72215,214106),(72216,214107),(72217,211648),(72218,211647),(72220,211648),
      (72221,211649),(72222,211649),(72226,210792),(72227,211648),(72229,211649),
      (72230,211648),(72231,211648),(72232,211648),(72234,211649),(72235,214105),(72236,211670));

COMMIT;
