-- Build 26972 has Normal Scenario (12) and Heroic Scenario (11) for these maps.
-- The imported combat scenario spawns had mask 0, so neither grid loaded them.
START TRANSACTION;
UPDATE creature SET spawnMask=6144 WHERE map IN (1005,1030,1099,1130,1131,1144) AND spawnMask=0;
UPDATE gameobject SET spawnMask=6144 WHERE map IN (1005,1030,1099,1130,1131,1144) AND spawnMask=0;
COMMIT;
