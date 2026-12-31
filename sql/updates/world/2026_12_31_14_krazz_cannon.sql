START TRANSACTION;

-- Reuse the native controlled seat from the Cataclysm Goblin Heavy Gun with the same model.
UPDATE creature_template SET VehicleId = 844, ScriptName = 'vehicle_krazz_cannon'
WHERE entry = 49680 AND VehicleId = 0 AND AIName = '' AND ScriptName = '';

-- Copy this actor's existing native spells into the action-bar slots used by Legion vehicles.
UPDATE creature_template AS t JOIN creature_template_spell s ON s.entry = t.entry AND s.spell = 92733
SET t.spell1 = 92733, t.spell2 = 92742, t.spell3 = 92743, t.spell4 = 92744, t.spell5 = 92745
WHERE t.entry = 49680 AND t.VehicleId = 844 AND t.ScriptName = 'vehicle_krazz_cannon'
  AND t.spell1 = 0 AND t.spell2 = 0 AND t.spell3 = 0 AND t.spell4 = 0 AND t.spell5 = 0;

-- These two platform positions are preserved in the later TrinityCore archive.
INSERT INTO creature (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, spawntimesecs)
SELECT p.guid, 49680, 0, 4922, 5137, 1, 1, '', p.x, p.y, p.z, p.yaw, 120
FROM (
    SELECT 540919 AS guid, -2784.33 AS x, -6415.75 AS y, 231.760 AS z, 2.98451 AS yaw
    UNION ALL SELECT 540920, -2745.85, -6507.33, 300.723, 4.48550
) p
JOIN creature_template t ON t.entry = 49680 AND t.VehicleId = 844 AND t.ScriptName = 'vehicle_krazz_cannon'
WHERE NOT EXISTS (SELECT 1 FROM creature c WHERE c.guid = p.guid OR (c.id = 49680 AND c.map = 0
    AND ABS(c.position_x - p.x) < 0.1 AND ABS(c.position_y - p.y) < 0.1 AND ABS(c.position_z - p.z) < 0.1));

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 92793, 'spell_krazz_cannon_boarding'
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names s WHERE s.spell_id = 92793 AND s.ScriptName = 'spell_krazz_cannon_boarding');

-- Restrict the scripted ammunition to its original Wildhammer objective.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, Comment)
SELECT 13, 3, 92734, 0, 0, 31, 0, 3, 49683, 'Exploding Stuff hits Wildhammer Stormtalons'
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 13 AND c.SourceEntry = 92734
    AND c.SourceGroup = 3 AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 31 AND c.ConditionTarget = 0
    AND c.ConditionValue1 = 3 AND c.ConditionValue2 = 49683);

COMMIT;
