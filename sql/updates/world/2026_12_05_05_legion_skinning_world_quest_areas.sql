-- The original beasts are spread across multiple areas of their respective zones.
UPDATE world_quest_update w
JOIN (
    SELECT 41333 AS QuestID,282223 AS ObjectiveID,10992 AS VariableID,7558 AS Zone,100409 AS Beast,134810 AS Item
    UNION ALL SELECT 41343,282234,11001,7541,107667,134817
) route ON route.QuestID=w.QuestID AND route.VariableID=w.VariableID
JOIN quest_template q ON q.ID=w.QuestID AND q.QuestType=3 AND q.QuestInfoID=124 AND q.QuestSortID=route.Zone AND q.AreaGroupID=0
JOIN quest_objectives objective ON objective.ID=route.ObjectiveID AND objective.QuestID=q.ID
    AND objective.Type=1 AND objective.ObjectID=route.Item AND objective.Amount=8 AND objective.Bugged=0
JOIN creature_template beast ON beast.entry=route.Beast
JOIN skinning_loot_template source ON source.Entry=beast.skinloot AND source.Item=route.Item AND source.QuestRequired=1
SET w.AreaID=CAST(route.Zone AS CHAR)
WHERE w.AreaID='' AND w.Timer=43200 AND w.EventID=0
    AND EXISTS (SELECT 1 FROM creature spawn WHERE spawn.id=route.Beast AND spawn.map=1220 AND spawn.zoneId=route.Zone);
