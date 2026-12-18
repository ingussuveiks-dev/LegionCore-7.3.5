-- Restore the three clues at their original quest coordinates.
START TRANSACTION;

-- The native staff and journal NPC templates use generic displays. Use visible
-- props that invoke the original credit/conversation spells on the clicking player.
INSERT INTO gameobject_template (entry, type, displayId, name, IconName, size, Data1, Data3, Data10, Data16, Data17)
SELECT clue.entry, 10, clue.displayId, names.Name1, 'questinteract', 1, 43645, 3000, clue.spellId, 1, 1
FROM (
    SELECT 940645 AS entry, 12162 AS displayId, 111102 AS original, 221238 AS spellId
    UNION ALL SELECT 940646, 560, 111104, 221250
) AS clue
JOIN creature_template_wdb AS names ON names.Entry = clue.original
JOIN npc_spellclick_spells AS click ON click.npc_entry = clue.original AND click.spell_id = clue.spellId AND click.cast_flags = 1
WHERE NOT EXISTS (SELECT 1 FROM gameobject_template AS existing WHERE existing.entry = clue.entry);

INSERT INTO gameobject (guid, id, map, zoneId, areaId, position_x, position_y, position_z, orientation,
    rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT clue.guid, template.entry, poi.MapID, 5144, clue.areaId, point.X, point.Y, clue.height, 0, 0, 0, 0, 1, 120, 255, 1
FROM (
    SELECT 285599 AS objectiveId, 111102 AS objectiveObject, 0 AS objectiveType, 940645 AS entry,
        221238 AS spellId, 460043645 AS guid, 4967 AS areaId, -7180 AS x, 4717 AS y, -595.88 AS height
    UNION ALL SELECT 285600, 252304, 2, 252304, 0, 460143645, 5089, -6584, 4782, -594.48
    UNION ALL SELECT 285601, 111104, 0, 940646, 221250, 460243645, 4967, -6932, 5077, -609.95
) AS clue
JOIN quest_objectives AS objective ON objective.ID = clue.objectiveId AND objective.QuestID = 43645
    AND objective.Type = clue.objectiveType AND objective.ObjectID = clue.objectiveObject AND objective.Amount = 1
JOIN quest_poi AS poi ON poi.QuestID = objective.QuestID AND poi.QuestObjectiveID = objective.ID
    AND poi.MapID = 0 AND poi.WorldMapAreaId = 615
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
JOIN gameobject_template AS template ON template.entry = clue.entry AND template.type = 10
    AND template.Data1 = 43645 AND template.Data10 = clue.spellId
WHERE point.X = clue.x AND point.Y = clue.y
    AND NOT EXISTS (SELECT 1 FROM gameobject AS existing WHERE existing.guid = clue.guid
        OR (existing.id = clue.entry AND existing.map = poi.MapID));

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 17, 0, clue.spellId, 0, 0,
    gate.type, 0, gate.value1, IF(gate.type = 41, clue.objectiveObject, 0), IF(gate.type = 41, 1, 0),
    gate.negate, 0, '', gate.comment
FROM (SELECT 111102 AS objectiveObject, 221238 AS spellId UNION ALL SELECT 111104, 221250) AS clue
CROSS JOIN (
    SELECT 9 AS type, 43645 AS value1, 0 AS negate, 'Wavespeaker clue requires active Wavespeaker Trail' AS comment
    UNION ALL SELECT 15, 64, 0, 'Wavespeaker clue requires a Shaman'
    UNION ALL SELECT 22, 0, 0, 'Wavespeaker clue is in the outdoor Vashj''ir map'
    UNION ALL SELECT 36, 0, 0, 'Wavespeaker clue requires a living player'
    UNION ALL SELECT 41, 43645, 1, 'Wavespeaker clue can be examined once per quest attempt'
) AS gate
WHERE NOT EXISTS (SELECT 1 FROM conditions AS existing WHERE existing.SourceTypeOrReferenceId = 17
    AND existing.SourceGroup = 0 AND existing.SourceEntry = clue.spellId AND existing.SourceId = 0
    AND existing.ElseGroup = 0 AND existing.ConditionTypeOrReference = gate.type AND existing.ConditionTarget = 0
    AND existing.ConditionValue1 = gate.value1 AND existing.ConditionValue2 = IF(gate.type = 41, clue.objectiveObject, 0)
    AND existing.ConditionValue3 = IF(gate.type = 41, 1, 0) AND existing.NegativeCondition = gate.negate);

-- Publish three coordinate markers tied to the actual objectives; the -1 row handles turn-in.
UPDATE quest_poi AS poi
JOIN quest_objectives AS objective ON objective.ID = poi.QuestObjectiveID AND objective.QuestID = poi.QuestID
    AND objective.ObjectID = poi.QuestObjectID AND objective.StorageIndex = poi.ObjectiveIndex
SET poi.BlobIndex = poi.Idx1, poi.Flags = 2, poi.WoDUnk1 = 0
WHERE poi.QuestID = 43645 AND poi.MapID = 0 AND poi.WorldMapAreaId = 615 AND poi.BlobIndex = 0 AND poi.Flags = 0
    AND (poi.Idx1, poi.QuestObjectiveID, poi.WoDUnk1) IN ((1, 285599, 1216657), (2, 285600, 1216691), (3, 285601, 1216699));

DELETE poi, point FROM quest_poi AS poi
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
WHERE poi.QuestID = 43645 AND poi.Idx1 = 4 AND poi.BlobIndex = 0 AND poi.ObjectiveIndex = 32 AND poi.QuestObjectiveID = 0
    AND poi.MapID = 0 AND poi.WorldMapAreaId = 615 AND poi.WoDUnk1 = 1216656 AND point.X = -6801 AND point.Y = 4567;

SET @wavespeaker_original = 'Locate three clues to the whereabouts of Wavespeaker Adelee within the Ruins of Vashj''ir.';
SET @wavespeaker_directions = CONCAT(@wavespeaker_original,
    ' Search the lower ruins for Adelee''s Staff, the Ancient Wavestone, and Adelee''s Journal. The journal is inside the temple; enter at the lower level.');

UPDATE quest_template SET LogDescription = @wavespeaker_directions WHERE ID = 43645 AND LogDescription = @wavespeaker_original;
UPDATE quest_template_locale SET LogDescription = @wavespeaker_directions
WHERE ID = 43645 AND locale = 'enUS' AND LogDescription = @wavespeaker_original;

COMMIT;
