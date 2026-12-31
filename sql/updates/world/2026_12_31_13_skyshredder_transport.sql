START TRANSACTION;

-- TDB 735.00 uses transport 26 with native route 2600 and passenger map 765.
INSERT INTO transports (guid, entry, name, ScriptName)
SELECT 26, 207227, 'Krazzworks Attack Zeppelin', ''
FROM gameobject_template t
WHERE t.entry = 207227 AND t.type = 15 AND t.Data0 = 2600 AND t.Data6 = 765
  AND NOT EXISTS (SELECT 1 FROM transports s WHERE s.guid = 26 OR s.entry = 207227);

-- Patch receives Reprisal and offers Off The Wall on the moving deck.
-- Use the walkable deck beside the native landing actor 53550.
UPDATE creature SET map = 765, zoneId = 4922, areaId = 5140,
    position_x = -5.14235, position_y = -4.51182, position_z = -17.6076, orientation = 4.71239
WHERE guid = 153905 AND id = 49378 AND map = 0 AND areaId = 5140
  AND EXISTS (SELECT 1 FROM transports s WHERE s.guid = 26 AND s.entry = 207227);

-- The other Patch already receives these two shore quests and remains near their objectives.
INSERT INTO creature_queststarter (id, quest)
SELECT 49000, s.quest FROM creature_queststarter s
JOIN creature_questender e ON e.id = 49000 AND e.quest = s.quest
JOIN creature c ON c.guid = 153905 AND c.id = 49378 AND c.map = 765
WHERE s.id = 49378 AND s.quest IN (28593, 28594)
  AND NOT EXISTS (SELECT 1 FROM creature_queststarter t WHERE t.id = 49000 AND t.quest = s.quest);

DELETE s FROM creature_queststarter s
JOIN creature_queststarter t ON t.id = 49000 AND t.quest = s.quest
JOIN creature c ON c.guid = 153905 AND c.id = 49378 AND c.map = 765
WHERE s.id = 49378 AND s.quest IN (28593, 28594);

-- Preserve the original cannon placement from the same archive.
INSERT INTO gameobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT 540902, 207277, 0, 4922, 5140, 1, 1, '', -4847.02, -6587.74, 9.41676, 1.20428, 0, 0, 0.566407, 0.824125, 120, 255, 1
FROM gameobject_template t WHERE t.entry = 207277 AND t.type = 5
  AND NOT EXISTS (SELECT 1 FROM gameobject g WHERE g.guid = 540902 OR (g.id = 207277 AND g.map = 0 AND g.areaId = 5140));

-- The original deck turrets use native spell-click 57346 for participating Horde players.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 18, 49135, 57346, 0, 0, p.predicate, 0, p.value, 'Skyshredder turret rider admission'
FROM (SELECT 6 AS predicate, 67 AS value UNION ALL SELECT 9, 28591) p
JOIN npc_spellclick_spells s ON s.npc_entry = 49135 AND s.spell_id = 57346
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 18 AND c.SourceGroup = 49135
    AND c.SourceEntry = 57346 AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = p.predicate
    AND c.ConditionTarget = 0 AND c.ConditionValue1 = p.value);

COMMIT;
