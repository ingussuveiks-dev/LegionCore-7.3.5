-- Both existing rotations deliver the same Enchant Cloak to Veridis Fallon.
UPDATE world_quest_update w
JOIN world_quest_update paired ON paired.QuestID=w.QuestID AND paired.VariableID=13413
    AND paired.EventID=0 AND paired.Timer=86400 AND TRIM(paired.AreaID)='7355'
JOIN quest_template q ON q.ID=w.QuestID AND q.QuestType=3 AND q.QuestInfoID=123 AND q.QuestSortID=7334 AND q.AreaGroupID=0
JOIN quest_objectives objective ON objective.ID=282634 AND objective.QuestID=q.ID
    AND objective.Type=1 AND objective.ObjectID=128537 AND objective.Amount=1 AND objective.Bugged=0
JOIN creature_questender receiver ON receiver.quest=q.ID AND receiver.id=107376
JOIN creature spawn ON spawn.guid=270976 AND spawn.id=receiver.id AND spawn.map=1220 AND spawn.zoneId=7334 AND spawn.areaId=7355
SET w.AreaID='7355'
WHERE w.QuestID=41669 AND w.VariableID=11312 AND w.EventID=0 AND w.Timer=86400 AND w.AreaID='';
