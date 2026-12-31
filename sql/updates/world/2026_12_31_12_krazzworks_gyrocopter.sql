START TRANSACTION;

-- TDB 735.00 records Newt and the clickable gyrocopter on the Highbank tower.
INSERT INTO creature (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, spawntimesecs)
SELECT p.guid, p.entry, 0, 4922, 5140, 1, 1, '', p.x, p.y, p.z, p.yaw, 120
FROM (
    SELECT 540917 AS guid, 49003 AS entry, -5006.19 AS x, -6767.42 AS y, 44.4698 AS z, 0.15708 AS yaw
    UNION ALL SELECT 540918, 50268, -5013.68, -6764.20, 44.7023, 2.74017
) p
JOIN creature_template t ON t.entry = p.entry
WHERE NOT EXISTS (SELECT 1 FROM creature c WHERE c.guid = p.guid OR (c.id = p.entry AND c.map = 0
    AND ABS(c.position_x - p.x) < 0.1 AND ABS(c.position_y - p.y) < 0.1 AND ABS(c.position_z - p.z) < 0.1));

-- The original model 25587 also uses the native single-passenger military gyrocopter seat on 37145.
UPDATE creature_template SET VehicleId = 564, ScriptName = 'npc_krazzworks_gyrocopter'
WHERE entry = 50267 AND VehicleId = 0 AND AIName = '' AND ScriptName = '';

-- Preserve the existing 50268 spell-click and let native nearby-entry selection find the parked taxi.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, Comment)
SELECT 13, 1, 93323, 0, 0, 31, 0, 3, 50268, 'Krazzworks exit taxi uses the parked gyrocopter as its destination'
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 13 AND c.SourceEntry = 93323
    AND c.SourceGroup = 1 AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 31 AND c.ConditionTarget = 0
    AND c.ConditionValue1 = 3 AND c.ConditionValue2 = 50268);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 93323, 'spell_krazzworks_gyrocopter'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names s WHERE s.spell_id = 93323 AND s.ScriptName = 'spell_krazzworks_gyrocopter');

COMMIT;
