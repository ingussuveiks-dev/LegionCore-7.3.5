-- The ordinary reward spell 91847 already starts movie 22.
DELETE FROM quest_end_scripts WHERE id = 14126
  AND ((delay = 0 AND command = 34 AND datalong = 22 AND datalong2 = 0 AND dataint = 0 AND x = 0 AND y = 0 AND z = 0 AND o = 0)
    OR (delay = 2 AND command = 6 AND datalong = 648 AND datalong2 = 0 AND dataint = 0
      AND ABS(x - 533.77) < 0.001 AND ABS(y - 3274.62) < 0.001 AND ABS(z - 0.198194) < 0.00001
      AND ABS(o - 4.90527) < 0.00001));
UPDATE quest_template SET CompleteScript = 0
WHERE ID = 14126 AND CompleteScript = 14126 AND NOT EXISTS (SELECT 1 FROM quest_end_scripts WHERE id = 14126);

-- Keep the existing mortar landing. Restore the matching 735.00 arrival and homebind.
INSERT INTO spell_target_position (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 74100, 648, 534.835, 3272.92, 0.171872, 0
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position WHERE id = 74100);

-- Historical ladder spawn and its working deck landing on the 26972 yacht.
INSERT INTO gameobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId, position_x, position_y, position_z,
    orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state, isActive)
SELECT 223113, 201791, 648, 4737, 4767, 1, 8, '', -7863.34, 1831.32, -3.09093,
    6.26573, 0, 0, 0.00872759, -0.999962, 120, 255, 1, 1
WHERE NOT EXISTS (SELECT 1 FROM gameobject WHERE guid = 223113 OR (id = 201791 AND map = 648));
INSERT INTO spell_target_position (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 70390, 648, -7861.38, 1832.66, 7.59, 0
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position WHERE id = 70390);

UPDATE gameobject_template SET ScriptName = 'go_kezan_yacht_boarding'
WHERE (entry, Data0) IN ((207355, 92629), (201791, 70389)) AND type = 22 AND ScriptName = '' AND AIName = '';

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT wanted.spell, 'spell_kezan_yacht_boarding' FROM (SELECT 92629 AS spell UNION ALL SELECT 70389) AS wanted
WHERE NOT EXISTS (SELECT 1 FROM spell_script_names AS existing WHERE existing.spell_id = wanted.spell
  AND existing.ScriptName = 'spell_kezan_yacht_boarding');

-- The beach revival precedes the offer of Don't Go Into the Light.
UPDATE spell_area SET quest_end_status = 1
WHERE spell = 69010 AND area = 4720 AND quest_start = 14126 AND quest_start_status = 64
  AND quest_end = 14239 AND quest_end_status = 74 AND autocast = 1;
