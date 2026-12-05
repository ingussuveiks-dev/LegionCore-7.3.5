-- The original Stormheim map point and open-water fishing loot reveal the task's area.
UPDATE world_quest_update w
JOIN quest_template q ON q.ID=w.QuestID AND q.QuestType=3 AND q.QuestInfoID=130 AND q.QuestSortID=7541 AND q.AreaGroupID=0
JOIN quest_objectives objective ON objective.ID=282155 AND objective.QuestID=q.ID
    AND objective.Type=1 AND objective.ObjectID=134571 AND objective.Amount=10 AND objective.Bugged=0
JOIN quest_poi poi ON poi.QuestID=q.ID AND poi.QuestObjectiveID=objective.ID AND poi.MapID=1220 AND poi.WorldMapAreaId=1017
JOIN quest_poi_points point ON point.QuestID=poi.QuestID AND point.Idx1=poi.Idx1 AND point.X=2780 AND point.Y=2323
JOIN fishing_loot_template fish ON fish.Entry=q.QuestSortID AND fish.Item=objective.ObjectID AND fish.QuestRequired=1 AND fish.Chance>0
SET w.AreaID='8337'
WHERE w.QuestID=41275 AND w.VariableID=10941 AND w.EventID=0 AND w.Timer=43200 AND w.AreaID='';
