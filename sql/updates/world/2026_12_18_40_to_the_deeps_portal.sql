-- Point To the Deeps' existing Dalaran travel marker at the Maelstrom portal.
-- Spawn tracking 1194536 is also used for this portal by the class hall quests.
SET @to_the_deeps_original := 'Travel to the Ruins of Vashj''ir with Erunak.';
SET @to_the_deeps_directions := CONCAT(@to_the_deeps_original,
    ' From Dalaran, use the Portal to the Maelstrom at Krasus'' Landing near the flight master.');

UPDATE quest_poi AS poi
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
JOIN gameobject AS portal ON portal.guid = 110610 AND portal.id = 251311 AND portal.map = poi.MapID
JOIN gameobject_template AS portal_template ON portal_template.entry = portal.id
    AND portal_template.type = 22 AND portal_template.Data0 = 215792
JOIN spell_target_position AS destination ON destination.id = portal_template.Data0 AND destination.target_map = 1469
JOIN quest_template AS quest ON quest.ID = poi.QuestID
LEFT JOIN quest_template_locale AS english ON english.ID = quest.ID AND english.locale = 'enUS'
    AND english.LogDescription = @to_the_deeps_original
SET poi.WoDUnk1 = 1194536, point.X = ROUND(portal.position_x), point.Y = ROUND(portal.position_y),
    quest.LogDescription = @to_the_deeps_directions, english.LogDescription = @to_the_deeps_directions
WHERE poi.QuestID = 43644 AND poi.BlobIndex = 0 AND poi.Idx1 = 1 AND poi.ObjectiveIndex = 32
  AND poi.MapID = 1220 AND poi.WorldMapAreaId = 1014 AND poi.Floor = 10
  AND quest.LogDescription IN (@to_the_deeps_original, @to_the_deeps_directions)
  AND ((poi.WoDUnk1 = 1137877 AND point.X = -831 AND point.Y = 4259)
     OR (poi.WoDUnk1 = 1194536 AND point.X = ROUND(portal.position_x) AND point.Y = ROUND(portal.position_y)));
