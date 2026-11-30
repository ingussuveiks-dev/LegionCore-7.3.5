-- Withered Outcast 91157 was imported 48 times at the same point in area 7340.
-- Keep the first original spawn and all 15 other positions and respawn times.
START TRANSACTION;

SET @outcast_phase = '7564 6893 6886 6646 6595 5433 4793 4436 4270';
SET @outcast_duplicates =
    (SELECT COUNT(*) FROM creature WHERE id=91157 AND map=1220 AND zoneId=7334 AND areaId=7340
        AND ABS(position_x-668.163)<0.001 AND ABS(position_y-6622.92)<0.001 AND ABS(position_z-60.3011)<0.001)=48
    AND (SELECT COUNT(*) FROM creature WHERE id=91157 AND map=1220 AND zoneId=7334 AND areaId=7340
        AND spawnMask=1 AND phaseMask=1 AND PhaseId=@outcast_phase AND MovementType=0 AND spawntimesecs=300
        AND ABS(position_x-668.163)<0.001 AND ABS(position_y-6622.92)<0.001 AND ABS(position_z-60.3011)<0.001
        AND guid IN (338349,338356,338358,338359,338360,338361,338366,338368,338369,338379,338380,338382,
            338388,338389,338391,338401,338403,338404,338406,338409,338410,338411,338416,338418,
            338425,338427,338428,338429,338434,338435,338437,338438,338447,338448,338452,338453,
            338454,338455,338457,338458,338461,338469,338471,338472,338475,338476,338477,338479))=48;

DELETE FROM creature
WHERE id=91157 AND map=1220 AND zoneId=7334 AND areaId=7340 AND guid<>338349
    AND spawnMask=1 AND phaseMask=1 AND PhaseId=@outcast_phase AND MovementType=0 AND spawntimesecs=300
    AND ABS(position_x-668.163)<0.001 AND ABS(position_y-6622.92)<0.001 AND ABS(position_z-60.3011)<0.001
    AND @outcast_duplicates;

COMMIT;
