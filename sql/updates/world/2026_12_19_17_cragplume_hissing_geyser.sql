-- Hissing Geyser is the native focus 1831 for Aren's Thermometer (158033).
-- Place the original object in Cragplume Depths at its route map marker on the lower WMO floor.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`,
                          `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT 19616929, 229060, 1116, 6721, 6885, 6549.0, 818.4, 172.97, 0, 1, 180, 255, 1
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `guid` = 19616929 OR (`id` = 229060 AND `map` = 1116));
