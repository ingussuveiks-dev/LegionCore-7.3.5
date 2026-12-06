-- Positions reconstructed from the fourteen Val'sharah map observations and the 26972 terrain.
INSERT IGNORE INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
 `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT site.`guid`, fruit.`entry`, 1220, 7558, 8278, 1, 1, site.`x`, site.`y`, site.`z`, 0, 0, 0, 0, 1, 180, 255, 1
FROM (
    SELECT 25301001 AS `guid`, 2349.467 AS `x`, 5969.375 AS `y`, 184.066 AS `z`
    UNION ALL SELECT 25301002, 2268.663, 5947.333, 169.026
    UNION ALL SELECT 25301003, 2264.990, 5947.333, 169.229
    UNION ALL SELECT 25301004, 2287.027, 5908.760, 162.867
    UNION ALL SELECT 25301005, 2206.223, 5903.250, 160.984
    UNION ALL SELECT 25301006, 2242.952, 5897.739, 159.166
    UNION ALL SELECT 25301007, 2342.121, 5870.187, 164.052
    UNION ALL SELECT 25301008, 2209.896, 5870.187, 162.872
    UNION ALL SELECT 25301009, 2231.933, 5864.677, 161.248
    UNION ALL SELECT 25301010, 2334.775, 5837.125, 162.121
    UNION ALL SELECT 25301011, 2272.336, 5837.125, 158.284
    UNION ALL SELECT 25301012, 2309.065, 5831.614, 165.858
    UNION ALL SELECT 25301013, 2268.663, 5831.614, 158.151
    UNION ALL SELECT 25301014, 2235.606, 5831.614, 161.792
) site
JOIN `gameobject_template` fruit ON fruit.`entry` = 251419 AND fruit.`type` = 3 AND fruit.`questItem1` = 138788
JOIN `gameobject_loot_template` loot ON loot.`Entry` = fruit.`Data1` AND loot.`Item` = 138788
    AND loot.`QuestRequired` = 1 AND loot.`Chance` = 100 AND loot.`MinCount` = 1 AND loot.`MaxCount` = 1
JOIN `quest_objectives` item ON item.`QuestID` = 42857 AND item.`Type` = 1 AND item.`ObjectID` = loot.`Item` AND item.`Amount` = 5;
