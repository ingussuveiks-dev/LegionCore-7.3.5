-- The Coming Storm's travel markers follow the existing portals to Pandaria.
-- Conditions 923 and 924 are the native Horde and Alliance map filters.
START TRANSACTION;

SET @coming_storm_original := 'Travel to Pandaria and speak to the White Tiger at his temple.';
SET @coming_storm_directions := CONCAT(
    'From the Maelstrom, take the Portal to Dalaran. In Dalaran, use the Portal to Vale of Eternal Blossoms ',
    'in Windrunner''s Sanctuary (Horde) or Greyfang Enclave (Alliance). ',
    'Then travel to the Temple of the White Tiger in Kun-Lai Summit and speak to Xuen.');

UPDATE quest_poi AS poi
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
JOIN gameobject AS portal ON portal.guid = 110544 AND portal.id = 246007 AND portal.map = poi.MapID
SET poi.PlayerConditionID = 923, poi.WoDUnk1 = 0, poi.VerifiedBuild = 0,
    point.X = ROUND(portal.position_x), point.Y = ROUND(portal.position_y), point.VerifiedBuild = 0
WHERE poi.QuestID = 43334 AND poi.BlobIndex = 0 AND poi.Idx1 = 1 AND poi.ObjectiveIndex = 32
  AND poi.MapID = 1220 AND poi.WorldMapAreaId = 1014 AND poi.Floor = 10
  AND poi.PlayerConditionID = 0 AND poi.WoDUnk1 = 1215627 AND point.X = -841 AND point.Y = 4258;

INSERT INTO quest_poi (QuestID, BlobIndex, Idx1, ObjectiveIndex, QuestObjectiveID, QuestObjectID,
    MapID, WorldMapAreaId, Floor, Priority, Flags, WorldEffectID, PlayerConditionID, WoDUnk1,
    AlwaysAllowMergingBlobs, VerifiedBuild)
SELECT 43334, route.Idx1 - 1, route.Idx1, 32, 0, 0,
    portal.map, route.WorldMapAreaId, route.Floor, 0, 0, 0, route.PlayerConditionID, 0, 0, 0
FROM (
    SELECT 2 AS Idx1, 110345 AS Guid, 246006 AS Entry, 1220 AS MapID,
        1014 AS WorldMapAreaId, 10 AS Floor, 924 AS PlayerConditionID
    UNION ALL SELECT 3, 126612, 251313, 1469, 1057, 0, 0
) AS route
JOIN gameobject AS portal ON portal.guid = route.Guid AND portal.id = route.Entry AND portal.map = route.MapID
WHERE NOT EXISTS (SELECT 1 FROM quest_poi WHERE QuestID = 43334 AND Idx1 = route.Idx1)
  AND NOT EXISTS (SELECT 1 FROM quest_poi_points WHERE QuestID = 43334 AND Idx1 = route.Idx1);

INSERT INTO quest_poi_points (QuestID, Idx1, Idx2, X, Y, VerifiedBuild)
SELECT poi.QuestID, poi.Idx1, 0, ROUND(portal.position_x), ROUND(portal.position_y), 0
FROM quest_poi AS poi
JOIN gameobject AS portal ON portal.map = poi.MapID
    AND ((poi.Idx1 = 2 AND poi.PlayerConditionID = 924 AND portal.guid = 110345 AND portal.id = 246006)
      OR (poi.Idx1 = 3 AND poi.PlayerConditionID = 0 AND portal.guid = 126612 AND portal.id = 251313))
WHERE poi.QuestID = 43334 AND poi.ObjectiveIndex = 32 AND poi.VerifiedBuild = 0
  AND NOT EXISTS (SELECT 1 FROM quest_poi_points WHERE QuestID = poi.QuestID AND Idx1 = poi.Idx1);

UPDATE quest_template
SET LogDescription = @coming_storm_directions
WHERE ID = 43334 AND LogDescription = @coming_storm_original;

UPDATE quest_template_locale
SET LogDescription = @coming_storm_directions
WHERE ID = 43334 AND locale = 'enUS' AND LogDescription = @coming_storm_original;

COMMIT;
