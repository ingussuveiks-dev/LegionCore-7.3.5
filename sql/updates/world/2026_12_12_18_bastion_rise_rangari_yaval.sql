-- Quest POI 36632/274999 marks Rangari Yaval at (4553, 1272), beside taxi node 1511.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `curhealth`)
SELECT 25991518, 84507, 1116, 6721, 6878, 1, 1, 4552.27, 1274.56, 144.928, 0, 300, 1
WHERE NOT EXISTS (
    SELECT 1 FROM `creature`
    WHERE `id` = 84507 AND `map` = 1116
      AND ABS(`position_x` - 4552.27) < 20 AND ABS(`position_y` - 1274.56) < 20
);
