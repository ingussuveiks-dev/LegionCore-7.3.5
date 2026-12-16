-- LegionCore Vault placements. The two extant research templates use their own spell and lock.
START TRANSACTION;

INSERT IGNORE INTO gameobject
    (guid, id, map, zoneId, areaId, PhaseId, position_x, position_y, position_z, orientation,
     rotation2, rotation3, spawntimesecs, animprogress, state)
VALUES
    (25312720, 243948, 1220, 7503, 7806, '', 3481.5, 4340.5, 701.24, 0, 0, 1, 120, 255, 1),
    (25312721, 243950, 1220, 7503, 7806, '', 3634.0, 4227.0, 663.75, 0, 0, 1, 120, 255, 1);

-- This uses the actual 104733 death objective within its historical POI region.
UPDATE creature_template
SET faction = 14, exp = 6, minlevel = 98, maxlevel = 109, baseattacktime = 2000, rangeattacktime = 2000
WHERE entry = 104733 AND faction = 35 AND minlevel = 1 AND maxlevel = 1 AND lootid = 0 AND ScriptName = '';

INSERT IGNORE INTO creature_template_scaling
    (Entry, LevelScalingMin, LevelScalingMax, LevelScalingDuration, VerifiedBuild)
VALUES (104733, 98, 109, 100, 0);

INSERT IGNORE INTO creature
    (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId, position_x, position_y, position_z, orientation, spawntimesecs)
SELECT 25312730, 104733, 1220, 7503, 7806, 1, 1, '', 3389.0, 4306.48, 704.34, 4.3, 120
FROM creature_template
WHERE entry = 104733 AND faction = 14 AND exp = 6 AND minlevel = 98 AND maxlevel = 109 AND lootid = 0;

COMMIT;
