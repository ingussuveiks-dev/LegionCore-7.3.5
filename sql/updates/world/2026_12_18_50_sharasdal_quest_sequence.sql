-- Require the chosen restoration route, the Vashj'ir arrival and the completed search in order.
START TRANSACTION;

UPDATE quest_template_addon
SET PrevQuestID = 43644
WHERE ID = 43645 AND PrevQuestID = 0;

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 19, 0, requirement.quest, 0, 0, requirement.type, 0, requirement.value, 0, 0, 0, 0, '', requirement.description
FROM (
    SELECT 43644 AS quest, 8 AS type, 41330 AS value, 'To the Deeps requires choosing Sharas''dal' AS description
    UNION ALL SELECT 43644, 8, 41335, 'To the Deeps follows The Elements Call'
    UNION ALL SELECT 43644, 22, 1469, 'To the Deeps starts at the Maelstrom'
    UNION ALL SELECT 43645, 22, 0, 'Wavespeaker''s Trail starts in Vashj''ir'
    UNION ALL SELECT 40341, 8, 43645, 'Azshara''s Power follows Wavespeaker''s Trail'
) AS requirement
WHERE NOT EXISTS (SELECT 1 FROM conditions AS existing WHERE existing.SourceTypeOrReferenceId = 19
    AND existing.SourceGroup = 0 AND existing.SourceEntry = requirement.quest AND existing.SourceId = 0
    AND existing.ElseGroup = 0 AND existing.ConditionTypeOrReference = requirement.type AND existing.ConditionTarget = 0
    AND existing.ConditionValue1 = requirement.value AND existing.ConditionValue2 = 0
    AND existing.ConditionValue3 = 0 AND existing.NegativeCondition = 0);

-- Give the underwater questgiver a route to the same native artifact entrance.
INSERT INTO creature (guid, id, map, zoneId, areaId, position_x, position_y, position_z, orientation, spawntimesecs)
SELECT 460040341, bubble.id, 0, guide.zoneId, guide.areaId, point.X, point.Y, -1218.7, 4.41, 120
FROM creature AS bubble
JOIN creature AS guide ON guide.guid = 160397 AND guide.id = 53646 AND guide.map = 0 AND guide.zoneId = 5145
JOIN npc_spellclick_spells AS click ON click.npc_entry = bubble.id AND click.spell_id = 207683 AND click.cast_flags = 1
JOIN spell_target_position AS landing ON landing.id = click.spell_id AND landing.target_map = 1600
JOIN quest_poi AS poi ON poi.QuestID = 40341 AND poi.Idx1 = 2 AND poi.QuestObjectiveID = 285665 AND poi.MapID = 0
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
WHERE bubble.guid = 375330 AND bubble.id = 105872 AND bubble.map = 1469 AND point.X = -5572 AND point.Y = 5346
    AND NOT EXISTS (SELECT 1 FROM creature AS existing WHERE existing.guid = 460040341 OR (existing.id = bubble.id AND existing.map = 0));

INSERT INTO creature_movement_override (SpawnId, Ground, Swim, Flight, Rooted)
SELECT guid, 0, 1, 1, 1 FROM creature
WHERE guid = 460040341 AND id = 105872 AND map = 0
    AND NOT EXISTS (SELECT 1 FROM creature_movement_override WHERE SpawnId = 460040341);

-- Both the class hall and outdoor bubbles use the same guarded click spell.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 18, 105872, 207683, 0, 0, gate.type, 0, gate.value, 0, 0, 0, 0, '', gate.description
FROM (
    SELECT 9 AS type, 40341 AS value, 'Abyssal Maw bubble requires active Azshara''s Power' AS description
    UNION ALL SELECT 15, 64, 'Abyssal Maw bubble requires a Shaman'
    UNION ALL SELECT 36, 0, 'Abyssal Maw bubble requires a living player'
) AS gate
WHERE NOT EXISTS (SELECT 1 FROM conditions AS existing WHERE existing.SourceTypeOrReferenceId = 18
    AND existing.SourceGroup = 105872 AND existing.SourceEntry = 207683 AND existing.SourceId = 0
    AND existing.ElseGroup = 0 AND existing.ConditionTypeOrReference = gate.type AND existing.ConditionTarget = 0
    AND existing.ConditionValue1 = gate.value AND existing.ConditionValue2 = 0
    AND existing.ConditionValue3 = 0 AND existing.NegativeCondition = 0);

UPDATE quest_poi_points AS point
JOIN quest_poi AS poi ON poi.QuestID = point.QuestID AND poi.Idx1 = point.Idx1
JOIN creature AS bubble ON bubble.guid = 460040341 AND bubble.id = 105872 AND bubble.map = poi.MapID
SET point.X = ROUND(bubble.position_x), point.Y = ROUND(bubble.position_y)
WHERE point.QuestID = 40341 AND point.Idx1 = 1 AND point.Idx2 = 0 AND poi.QuestObjectiveID = 283383
    AND point.X = -5703 AND point.Y = 5357;

SET @sharasdal_original = 'Travel to the Throne of Tides and acquire Sharas''dal.';
SET @sharasdal_directions = 'Swim to the northwestern end of the Abyssal Depths and use the Bubble to the Abyssal Maw to enter the Throne of Tides and acquire Sharas''dal.';
UPDATE quest_template SET LogDescription = @sharasdal_directions WHERE ID = 40341 AND LogDescription = @sharasdal_original;
UPDATE quest_template_locale SET LogDescription = @sharasdal_directions
WHERE ID = 40341 AND locale = 'enUS' AND LogDescription = @sharasdal_original;

COMMIT;
