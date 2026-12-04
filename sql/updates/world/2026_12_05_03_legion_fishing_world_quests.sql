-- Bind each rotation to the area of its original quest-phased fishing hole.
UPDATE world_quest_update w
JOIN (
    SELECT 41243 AS QuestID,282102 AS ObjectiveID,10916 AS VariableID,254054 AS Pool,25179013 AS Spawn,7503 AS Zone,7731 AS Area,5971 AS Phase,134399 AS Fish
    UNION ALL SELECT 41270,282150,10936,247584,25179046,7558,7617,6321,134568
    UNION ALL SELECT 41609,282564,11255,247489,25179016,7503,7729,5972,134399
    UNION ALL SELECT 41610,282565,11256,254057,25179003,7334,7352,5486,134565
    UNION ALL SELECT 41611,282566,11257,247581,25179000,7334,7334,5485,134565
    UNION ALL SELECT 41612,282567,11258,254059,25179047,7558,7668,6322,134568
    UNION ALL SELECT 41613,282568,11259,254060,25179048,7558,8332,6323,134568
) route ON route.QuestID=w.QuestID AND route.VariableID=w.VariableID
JOIN quest_template q ON q.ID=w.QuestID AND q.QuestType=3 AND q.QuestSortID=route.Zone AND q.QuestInfoID=130 AND q.AreaGroupID=0
JOIN quest_objectives objective ON objective.ID=route.ObjectiveID AND objective.QuestID=q.ID
    AND objective.Type=1 AND objective.ObjectID=route.Fish AND objective.Amount=10 AND objective.Bugged=0
JOIN gameobject spawn ON spawn.guid=route.Spawn AND spawn.id=route.Pool AND spawn.map=1220
    AND spawn.zoneId=route.Zone AND spawn.areaId=route.Area AND spawn.phaseId=CAST(route.Phase AS CHAR)
JOIN phase_definitions phase ON phase.zoneId=route.Zone AND phase.phaseId=spawn.phaseId
JOIN conditions condition_row ON condition_row.SourceTypeOrReferenceId=23 AND condition_row.SourceGroup=phase.zoneId
    AND condition_row.SourceEntry=phase.entry AND condition_row.ConditionTypeOrReference=9
    AND condition_row.ConditionValue1=q.ID AND condition_row.NegativeCondition=0
SET w.AreaID=CAST(route.Area AS CHAR)
WHERE w.AreaID='' AND w.Timer=43200 AND w.EventID=0;

-- The original objective fish already has its own loot row. The former
-- FishingHole chestLoot values refer to empty loot templates in this dataset.
UPDATE gameobject_template pool
JOIN (
    SELECT 254054 AS Pool,64266 AS FormerLoot,134399 AS Fish,41243 AS QuestID
    UNION ALL SELECT 247584,65095,134568,41270
    UNION ALL SELECT 247489,64266,134399,41609
    UNION ALL SELECT 254057,65095,134565,41610
    UNION ALL SELECT 247581,65095,134565,41611
    UNION ALL SELECT 254059,65095,134568,41612
    UNION ALL SELECT 254060,64266,134568,41613
) route ON route.Pool=pool.entry
JOIN world_quest_update w ON w.QuestID=route.QuestID AND w.AreaID<>'' AND w.Timer=43200 AND w.EventID=0
JOIN gameobject_loot_template fish ON fish.Entry=pool.entry AND fish.Item=route.Fish AND fish.Reference=0 AND fish.Currency=0
LEFT JOIN gameobject_loot_template previous ON previous.Entry=route.FormerLoot
SET pool.Data1=pool.entry,fish.QuestRequired=1
WHERE pool.type=25 AND pool.Data1=route.FormerLoot AND previous.Entry IS NULL;
