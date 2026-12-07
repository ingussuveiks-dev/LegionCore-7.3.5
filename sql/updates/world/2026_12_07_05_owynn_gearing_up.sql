-- Restore Owynn's three containers at the original 7.3.5 quest map points.
-- Cave floors come from the matching Draenor map and VMAP data.
INSERT INTO `gameobject`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
     `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT site.guid, site.entry, 1116, 6720, 6968, 1, 1,
       site.x, site.y, site.z, 0, 1, 120, 255, 1
FROM (
    SELECT 25300921 AS guid, 228990 AS entry, 7403 AS x, 4463 AS y, 186.945 AS z
    UNION ALL SELECT 25300922, 229019, 7416, 4740, 181.067
    UNION ALL SELECT 25300923, 228577, 7655, 4823, 129.090
) AS site
JOIN `gameobject_template` AS chest ON chest.entry=site.entry AND chest.type=3 AND chest.Data1=site.entry
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` AS placed WHERE placed.id=site.entry AND placed.map=1116
)
ON DUPLICATE KEY UPDATE `guid`=`gameobject`.`guid`;

-- Each native chest supplies exactly one equipped piece to players who need it.
INSERT INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`)
VALUES (228990, 110229, 0, 100, 1, 1, 0, 1, 1),
       (229019, 110232, 0, 100, 1, 1, 0, 1, 1),
       (228577, 110149, 0, 100, 1, 1, 0, 1, 1)
ON DUPLICATE KEY UPDATE `Chance`=100, `QuestRequired`=1, `MinCount`=1, `MaxCount`=1;
