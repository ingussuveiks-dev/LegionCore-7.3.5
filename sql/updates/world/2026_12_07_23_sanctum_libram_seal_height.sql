-- Bring the Seal of the Light above the carpet at the Sanctum Libram.
UPDATE `gameobject` AS `spawn`
JOIN `gameobject_template` AS `template` ON `template`.`entry` = `spawn`.`id`
SET `spawn`.`position_z` = 51.32
WHERE `spawn`.`guid` = 115881 AND `spawn`.`id` = 243962 AND `spawn`.`map` = 0
  AND ABS(`spawn`.`position_z` - 51.2166) < 0.001
  AND `template`.`displayId` = 28496 AND `template`.`size` = 2;
