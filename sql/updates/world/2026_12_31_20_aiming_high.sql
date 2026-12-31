START TRANSACTION;

-- Put the focus on the walkable floor above the lower-deck bomb bunny.
INSERT INTO gameobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT 540903, t.entry, c.map, 4922, 5140, 1, 1, '',
    c.position_x, c.position_y, c.position_z + 1.0, 0, 0, 0, 0, 1, 120, 255, 1
FROM gameobject_template t
JOIN creature c ON c.guid = 11800255 AND c.id = 49225 AND c.map = 765
WHERE t.entry = 207296 AND t.type = 8 AND t.Data0 = 1705
    AND NOT EXISTS (SELECT 1 FROM gameobject g WHERE g.guid = 540903 OR (g.id = 207296 AND g.map = 765));

UPDATE creature_template
SET ScriptName = 'npc_aiming_high_fargo'
WHERE entry = 49020 AND AIName = '' AND ScriptName = ''
    AND EXISTS (SELECT 1 FROM creature WHERE guid = 153389 AND id = 49020 AND map = 0);

UPDATE gameobject_template
SET ScriptName = 'go_aiming_high_cannon'
WHERE entry = 207277 AND type = 5 AND ScriptName = ''
    AND EXISTS (SELECT 1 FROM gameobject WHERE guid = 540902 AND id = 207277 AND map = 0);

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 91787, 'spell_aiming_high_charge'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 91787 AND ScriptName = 'spell_aiming_high_charge');

COMMIT;
