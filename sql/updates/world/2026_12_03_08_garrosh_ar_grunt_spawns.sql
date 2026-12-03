-- Restore the six Grunts at the original Garrosh'ar Point coordinates.
-- Their historical spawn IDs are already used by other maps in Legion.
INSERT INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
        `orientation`, `spawntimesecs`, `spawndist`, `MovementType`)
VALUES
    (480450, 66282, 870, 5785, 5853, 1, 1, -697.645, -1634.88, 19.7308, 0.211779, 60, 5, 1),
    (480451, 66282, 870, 5785, 5853, 1, 1, -686.09, -1681.73, 15.2589, 2.51064, 60, 5, 1),
    (480452, 66282, 870, 5785, 5853, 1, 1, -687.629, -1660.68, 17.5506, 2.54598, 60, 5, 1),
    (480453, 66282, 870, 5785, 5853, 1, 1, -670.014, -1672.62, 15.708, 0.515729, 60, 5, 1),
    (480454, 66282, 870, 5785, 5853, 1, 1, -669.013, -1697.94, 16.7117, 0.635109, 60, 5, 1),
    (480455, 66282, 870, 5785, 5853, 1, 1, -672.803, -1712.95, 18.3744, 0.79144, 60, 5, 1)
ON DUPLICATE KEY UPDATE `guid` = `guid`;
