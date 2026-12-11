-- The Silver Hand (42120): use the altar trigger's native invisible display.
UPDATE `creature` AS `spawn`
JOIN `creature_template_wdb` AS `appearance` ON `appearance`.`Entry` = `spawn`.`id`
JOIN `creature_model_info` AS `model` ON `model`.`DisplayID` = 69718
SET `spawn`.`modelid` = 69718
WHERE `spawn`.`guid` = 362056 AND `spawn`.`id` = 106781 AND `spawn`.`map` = 1539
  AND `spawn`.`PhaseId` = '7004' AND `spawn`.`modelid` = 0
  AND `appearance`.`Displayid1` = 33225 AND `appearance`.`Displayid2` = 69718;

-- Restore the artifact name on the scripted loot object at that altar.
UPDATE `gameobject_template` AS `artifact`
JOIN `gameobject` AS `altar` ON `altar`.`id` = `artifact`.`entry`
SET `artifact`.`name` = 'The Silver Hand'
WHERE `artifact`.`entry` = 249824 AND `artifact`.`name` = 'Silver Plan'
  AND `artifact`.`type` = 3 AND `artifact`.`ScriptName` = 'go_art_silverhand'
  AND `altar`.`guid` = 134279 AND `altar`.`map` = 1539 AND `altar`.`PhaseId` = '7004';
