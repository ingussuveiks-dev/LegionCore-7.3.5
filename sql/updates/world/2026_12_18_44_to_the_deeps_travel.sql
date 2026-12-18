-- Restore the native Bubble to Vashj'ir click next to Maelstrom Erunak.
-- The landing uses spell 221694; the second Erunak stands at the quest's Vashj'ir turn-in point.
START TRANSACTION;

INSERT INTO creature (guid, id, map, zoneId, areaId, position_x, position_y, position_z, orientation, spawntimesecs)
SELECT 460043644, bubble.entry, erunak.map, erunak.zoneId, erunak.areaId,
    831.36, 1041.95, erunak.position_z, erunak.orientation, 300
FROM creature AS erunak
JOIN creature_template AS bubble ON bubble.entry = 111309 AND bubble.VehicleId = 4910
JOIN npc_spellclick_spells AS click ON click.npc_entry = bubble.entry AND click.spell_id = 223353 AND click.cast_flags = 1
WHERE erunak.guid = 375329 AND erunak.id = 96530 AND erunak.map = 1469
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid = 460043644 OR (id = 111309 AND map = 1469));

INSERT INTO creature (guid, id, map, zoneId, areaId, position_x, position_y, position_z, orientation, spawntimesecs)
SELECT 460143644, giver.id, landing.target_map, 5146, 5144, point.X, point.Y, landing.target_position_z, 5.31, 300
FROM creature_questender AS giver
JOIN spell_target_position AS landing ON landing.id = 221694 AND landing.target_map = 0
JOIN quest_poi AS poi ON poi.QuestID = giver.quest AND poi.ObjectiveIndex = -1 AND poi.MapID = landing.target_map
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
WHERE giver.quest = 43644 AND giver.id = 96530 AND point.X = -6801 AND point.Y = 4567
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid = 460143644 OR (id = 96530 AND map = 0
      AND ABS(position_x - point.X) < 40 AND ABS(position_y - point.Y) < 40));

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 18, 111309, 223353, 0, 0, gate.Type, gate.Target, gate.Value, 0, 0, 0, 0, '', gate.Comment
FROM (
    SELECT 9 AS Type, 0 AS Target, 43644 AS Value, 'Bubble to Vashj''ir requires active To the Deeps' AS Comment
    UNION ALL SELECT 15, 0, 64, 'Bubble to Vashj''ir requires a Shaman'
    UNION ALL SELECT 36, 0, 0, 'Bubble to Vashj''ir requires a living player'
    UNION ALL SELECT 22, 1, 1469, 'Bubble to Vashj''ir departs from the Maelstrom'
) AS gate
WHERE NOT EXISTS (SELECT 1 FROM conditions AS existing WHERE existing.SourceTypeOrReferenceId = 18
    AND existing.SourceGroup = 111309 AND existing.SourceEntry = 223353 AND existing.SourceId = 0
    AND existing.ElseGroup = 0 AND existing.ConditionTypeOrReference = gate.Type
    AND existing.ConditionTarget = gate.Target AND existing.ConditionValue1 = gate.Value AND existing.NegativeCondition = 0);

COMMIT;
