-- Restore the Forge level-three shipment workers and chests on the three small plots.
-- The level-two placements are projected between native plot anchors where needed.

INSERT INTO `garrison_building_creature` (`plotID`, `BuildID`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `building`)
SELECT placement.`plotID`, placement.`BuildID`, placement.`id`, placement.`map`, placement.`position_x`, placement.`position_y`, placement.`position_z`, placement.`orientation`, placement.`building`
FROM (
    SELECT 18 AS `plotID`, 118 AS `BuildID`, 79817 AS `id`, 1153 AS `map`, 5647.2652 AS `position_x`, 4503.422 AS `position_y`, 119.972 AS `position_z`, 1.631891 AS `orientation`, 0 AS `building`
    UNION ALL SELECT 18, 118, 79867, 1153, 5645.0794, 4505.613, 119.974, 1.631891, 0
    UNION ALL SELECT 19, 118, 79817, 1153, 5664.78, 4552.99, 119.9699, 3.5343, 0
    UNION ALL SELECT 19, 118, 79867, 1153, 5663.42, 4550.21, 119.9719, 3.5343, 0
    UNION ALL SELECT 20, 118, 79817, 1153, 5620.1138, 4507.2217, 119.972, 0.80286, 0
    UNION ALL SELECT 20, 118, 79867, 1153, 5620.2525, 4510.3134, 119.974, 0.80286, 0
    UNION ALL SELECT 18, 118, 77359, 1159, 1815.62, 230.615, 73.0119, 4.99164, 0
    UNION ALL SELECT 18, 118, 77792, 1159, 1820.61, 229.182, 72.7972, 0.0, 0
    UNION ALL SELECT 19, 118, 77359, 1159, 1833.32, 196.6, 72.7584, 0.0, 0
    UNION ALL SELECT 19, 118, 77792, 1159, 1829.39, 198.789, 72.609, 0.0, 0
    UNION ALL SELECT 20, 118, 77359, 1159, 1803.08, 191.115, 70.698, 0.008728, 0
    UNION ALL SELECT 20, 118, 77792, 1159, 1807.1, 199.119, 70.0289, 5.08603, 0
) AS placement
WHERE NOT EXISTS (
    SELECT 1 FROM `garrison_building_creature` AS existing
    WHERE existing.`BuildID` = placement.`BuildID` AND existing.`plotID` = placement.`plotID`
      AND ((placement.`map` = 1153 AND existing.`map` IN (1152, 1153, 1330))
        OR (placement.`map` = 1159 AND existing.`map` IN (1158, 1159, 1331)))
      AND existing.`id` = placement.`id`
);

INSERT INTO `garrison_building_gameobject` (`plotID`, `BuildID`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `building`)
SELECT placement.`plotID`, placement.`BuildID`, placement.`id`, placement.`map`, placement.`position_x`, placement.`position_y`, placement.`position_z`, placement.`orientation`, placement.`rotation0`, placement.`rotation1`, placement.`rotation2`, placement.`rotation3`, placement.`building`
FROM (
    SELECT 18 AS `plotID`, 118 AS `BuildID`, 237131 AS `id`, 1153 AS `map`, 5650.9892 AS `position_x`, 4512.2717 AS `position_y`, 119.27 AS `position_z`, 0.933751 AS `orientation`, 0.0 AS `rotation0`, 0.0 AS `rotation1`, 0.72837419 AS `rotation2`, 0.68517956 AS `rotation3`, 0 AS `building`
    UNION ALL SELECT 19, 118, 237131, 1153, 5655.2, 4553.63, 119.2679, 2.83616, 0.0, 0.0, 0.98078434, -0.19509507, 0
    UNION ALL SELECT 20, 118, 237131, 1153, 5629.1545, 4510.4548, 119.27, 0.10472, 0.0, 0.0, 0.39073554, 0.92050298, 0
    UNION ALL SELECT 18, 118, 236641, 1159, 1818.61, 222.93, 72.174, 0.279252, 0.0, 0.0, -0.60181525, 0.79863534, 0
    UNION ALL SELECT 19, 118, 236641, 1159, 1831.06, 205.137, 71.9859, 3.47321, 0.0, 0.0, 0.81411485, 0.58070389, 0
    UNION ALL SELECT 20, 118, 236641, 1159, 1804.35, 197.554, 70.0748, 3.5343, 0.0, 0.0, 0.83146953, 0.55557035, 0
) AS placement
WHERE NOT EXISTS (
    SELECT 1 FROM `garrison_building_gameobject` AS existing
    WHERE existing.`BuildID` = placement.`BuildID` AND existing.`plotID` = placement.`plotID`
      AND ((placement.`map` = 1153 AND existing.`map` IN (1152, 1153, 1330))
        OR (placement.`map` = 1159 AND existing.`map` IN (1158, 1159, 1331)))
      AND ((placement.`map` = 1153 AND existing.`id` IN (237123, 237127, 237131))
        OR (placement.`map` = 1159 AND existing.`id` IN (236403, 236640, 236641)))
);
