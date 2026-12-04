-- Spawn the public entrance visual independently of Star Hunter Watch Point.
DELETE `event`
FROM `game_event_gameobject` AS `event`
INNER JOIN `gameobject` AS `spawn` ON `spawn`.`guid` = `event`.`guid`
WHERE `event`.`eventEntry` = 108 AND `spawn`.`guid` = 59952
  AND `spawn`.`id` = 252248 AND `spawn`.`map` = 1220 AND `spawn`.`areaId` = 7659;
