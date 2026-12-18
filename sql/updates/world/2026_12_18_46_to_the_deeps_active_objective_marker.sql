-- Bind the Maelstrom point to the active travel objective rather than a zone transition.
UPDATE quest_poi AS poi
JOIN quest_poi_points AS point ON point.QuestID = poi.QuestID AND point.Idx1 = poi.Idx1 AND point.Idx2 = 0
JOIN quest_objectives AS objective ON objective.QuestID = poi.QuestID AND objective.ID = 285594
    AND objective.Type = 0 AND objective.ObjectID = 105805 AND objective.StorageIndex = 0 AND objective.Amount = 1
JOIN creature AS bubble ON bubble.guid = 460043644 AND bubble.id = 111309 AND bubble.map = poi.MapID
SET poi.ObjectiveIndex = objective.StorageIndex, poi.QuestObjectiveID = objective.ID,
    poi.QuestObjectID = objective.ObjectID, poi.Flags = 2, poi.WoDUnk1 = 0
WHERE poi.QuestID = 43644 AND poi.BlobIndex = 1 AND poi.Idx1 = 2 AND poi.ObjectiveIndex = 32
    AND poi.QuestObjectiveID = 0 AND poi.QuestObjectID = 0 AND poi.MapID = 1469 AND poi.WorldMapAreaId = 1057
    AND poi.Floor = 0 AND poi.Flags = 0 AND poi.WoDUnk1 = 1229055
    AND point.X = ROUND(bubble.position_x) AND point.Y = ROUND(bubble.position_y);
