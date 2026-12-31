START TRANSACTION;

UPDATE creature_template SET ScriptName = 'npc_highbank_shore_thordun'
WHERE entry = 45172 AND AIName = '' AND ScriptName = '';
UPDATE creature_template SET ScriptName = 'npc_highbank_lightning'
WHERE entry = 45768 AND VehicleId = 1146 AND AIName = '' AND ScriptName = '';

-- Native spell destinations from the Legion 7.3.5 TDB archive.
INSERT INTO spell_target_position (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT p.spell, 0, p.x, p.y, p.z, p.yaw
FROM (
    SELECT 85375 AS spell, -4471.21 AS x, -6004.44 AS y, 28.0845 AS z, 4.35598 AS yaw
    UNION ALL SELECT 85378, -4474.34, -6004.02, 28.2901, 3.83367
) p
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position s WHERE s.id = p.spell);

COMMIT;
