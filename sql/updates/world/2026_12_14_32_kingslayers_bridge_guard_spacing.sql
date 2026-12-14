-- Move the six bridge sentries off the Shadowstep landing and narrow their line
-- toward the center of the cobbles, leaving space beside the walls.
UPDATE `creature` AS c
JOIN (
    SELECT 360873 AS guid, -8527.74 AS old_x, 436.115 AS old_y, -8523.57 AS new_x, 431.73 AS new_y
    UNION ALL SELECT 360874, -8529.49, 435.705, -8524.80, 431.72
    UNION ALL SELECT 360884, -8526.78, 437.917, -8523.23, 433.09
    UNION ALL SELECT 360888, -8524.17, 440.134, -8521.72, 434.52
    UNION ALL SELECT 360890, -8521.51, 442.158, -8520.13, 435.79
    UNION ALL SELECT 360892, -8522.24, 440.486, -8520.34, 434.56
) AS formation ON formation.guid = c.guid
SET c.position_x = formation.new_x, c.position_y = formation.new_y
WHERE c.map = 1620 AND c.id = 108059 AND c.MovementType = 0
    AND ABS(c.position_x - formation.old_x) < 0.02 AND ABS(c.position_y - formation.old_y) < 0.02;
