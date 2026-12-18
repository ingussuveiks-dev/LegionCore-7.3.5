-- Restore Rangalag beside the staff and attach the stock left/right cosmetic chains to the pillars.
START TRANSACTION;

UPDATE creature_template AS template
SET template.AIName = 'SmartAI'
WHERE template.entry = 111181 AND template.AIName = '' AND template.ScriptName = ''
    AND NOT EXISTS (SELECT 1 FROM creature AS spawn WHERE spawn.id = 111181 AND spawn.guid <> 460443645);

INSERT INTO creature (guid, id, map, zoneId, areaId, position_x, position_y, position_z, orientation, spawntimesecs)
SELECT spawn.guid, spawn.entry, 0, 5144, 4967, spawn.x, spawn.y, spawn.z, 0.25, 120
FROM (
    SELECT 460443645 AS guid, 111181 AS entry, -7184.5 AS x, 4715.5 AS y, -595.88 AS z
    UNION ALL SELECT 460543645, 22515, -7187, 4710, -590.8
    UNION ALL SELECT 460643645, 22515, -7188, 4722, -590.8
) AS spawn
JOIN creature_template AS template ON template.entry = spawn.entry
JOIN creature_template AS guard ON guard.entry = 111181 AND guard.AIName = 'SmartAI' AND guard.ScriptName = ''
JOIN gameobject AS staff ON staff.guid = 460043645 AND staff.id = 940645 AND staff.map = 0
WHERE NOT EXISTS (SELECT 1 FROM creature AS existing WHERE existing.guid = spawn.guid
    OR (spawn.entry = 111181 AND existing.id = 111181 AND existing.map = 0));

INSERT INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance, event_flags,
    event_param1, event_param2, event_param3, event_param4, action_type, action_param1, action_param2, action_param3,
    action_param4, action_param5, target_type, comment)
SELECT -460443645, 0, script.id, script.link, script.eventType, script.phaseMask, 100, 0,
    script.initialMin, script.initialMax, script.repeatMin, script.repeatMax,
    script.actionType, script.param1, script.param2, script.param3, script.param4, script.param5, 1, script.comment
FROM (
    SELECT 0 AS id, 8 AS link, 11 AS eventType, 0 AS phaseMask, 0 AS initialMin, 0 AS initialMax,
        0 AS repeatMin, 0 AS repeatMax, 22 AS actionType, 1 AS param1, 0 AS param2, 0 AS param3,
        0 AS param4, 0 AS param5, 'Rangalag - On respawn - Enable the chains' AS comment
    UNION ALL SELECT 1, 0, 21, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 'Rangalag - On return home - Enable the chains'
    UNION ALL SELECT 2, 0, 1, 1, 250, 250, 1500, 1500, 86, 153166, 34, 10, 460543645, 22515, 'Rangalag - At home - Attach the left chain from its pillar'
    UNION ALL SELECT 3, 0, 1, 1, 250, 250, 1500, 1500, 86, 153167, 34, 10, 460643645, 22515, 'Rangalag - At home - Attach the right chain from its pillar'
    UNION ALL SELECT 4, 6, 4, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 'Rangalag - On aggro - Stop applying chains'
    UNION ALL SELECT 5, 6, 6, 0, 0, 0, 0, 0, 22, 0, 0, 0, 0, 0, 'Rangalag - On death - Stop applying chains'
    UNION ALL SELECT 6, 7, 61, 0, 0, 0, 0, 0, 28, 153166, 0, 0, 0, 0, 'Rangalag - Remove the left chain'
    UNION ALL SELECT 7, 0, 61, 0, 0, 0, 0, 0, 28, 153167, 0, 0, 0, 0, 'Rangalag - Remove the right chain'
    UNION ALL SELECT 8, 0, 61, 0, 0, 0, 0, 0, 8, 1, 0, 0, 0, 0, 'Rangalag - Fight back when attacked'
) AS script
JOIN creature AS guard ON guard.guid = 460443645 AND guard.id = 111181 AND guard.map = 0
JOIN creature AS leftAnchor ON leftAnchor.guid = 460543645 AND leftAnchor.id = 22515 AND leftAnchor.map = guard.map
JOIN creature AS rightAnchor ON rightAnchor.guid = 460643645 AND rightAnchor.id = 22515 AND rightAnchor.map = guard.map
WHERE NOT EXISTS (SELECT 1 FROM smart_scripts AS existing WHERE existing.entryorguid = -460443645
    AND existing.source_type = 0 AND existing.id = script.id);

COMMIT;
