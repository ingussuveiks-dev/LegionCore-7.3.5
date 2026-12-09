START TRANSACTION;

INSERT INTO eventobject_template (entry, name, radius, SpellID, WorldSafeLocID, Flags, ScriptName)
VALUES (2612, 'The Silver Hand - Whispering Forest camp entrance', 25, 0, 0, 0, 'eventobject_silver_hand_camp')
ON DUPLICATE KEY UPDATE entry = eventobject_template.entry;

-- The outdoor camp shares the coordinates of the scenario's first Travard.
INSERT INTO eventobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
                         position_x, position_y, position_z, orientation)
SELECT 410402, 2612, 0, 85, 5838, 1, 1, '', 2129.75, 2425.93, 119.282, 5.27013
FROM eventobject_template
WHERE entry = 2612 AND ScriptName = 'eventobject_silver_hand_camp'
ON DUPLICATE KEY UPDATE guid = eventobject.guid;

COMMIT;
