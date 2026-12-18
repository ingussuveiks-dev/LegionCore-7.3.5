-- Point the Maelstrom travel marker at the restored Bubble to Vashj'ir.
START TRANSACTION;

UPDATE quest_poi_points AS point
JOIN quest_poi AS poi ON poi.QuestID = point.QuestID AND poi.Idx1 = point.Idx1
JOIN creature AS bubble ON bubble.guid = 460043644 AND bubble.id = 111309 AND bubble.map = poi.MapID
SET point.X = ROUND(bubble.position_x), point.Y = ROUND(bubble.position_y)
WHERE poi.QuestID = 43644 AND poi.BlobIndex = 1 AND poi.Idx1 = 2 AND poi.ObjectiveIndex = 32
    AND poi.MapID = 1469 AND poi.WorldMapAreaId = 1057 AND point.Idx2 = 0
    AND point.X = 812 AND point.Y = 1054;

SET @to_the_deeps_portal := 'Travel to the Ruins of Vashj''ir with Erunak. From Dalaran, use the Portal to the Maelstrom at Krasus'' Landing near the flight master.';
SET @to_the_deeps_bubble := CONCAT(@to_the_deeps_portal,
    ' In the Maelstrom, click the Bubble to Vashj''ir beside Erunak. After arriving, speak to Erunak nearby.');

UPDATE quest_template AS quest
JOIN creature AS bubble ON bubble.guid = 460043644 AND bubble.id = 111309 AND bubble.map = 1469
SET quest.LogDescription = @to_the_deeps_bubble
WHERE quest.ID = 43644 AND quest.LogDescription = @to_the_deeps_portal;

UPDATE quest_template_locale AS quest
JOIN creature AS bubble ON bubble.guid = 460043644 AND bubble.id = 111309 AND bubble.map = 1469
SET quest.LogDescription = @to_the_deeps_bubble
WHERE quest.ID = 43644 AND quest.locale = 'enUS' AND quest.LogDescription = @to_the_deeps_portal;

COMMIT;
