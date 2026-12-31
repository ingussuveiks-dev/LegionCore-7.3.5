START TRANSACTION;

-- Register the original quest loot for native abandonment.
-- The two-unit drop from Frostilicus can leave eight Winterwater at a seven-item requirement.
-- Use the native surplus cleanup only for that quest.
UPDATE `quest_template` q
JOIN (
    SELECT 28518 AS QuestID, 64441 AS ItemID, 1 AS RequiredCount, 1 AS CleanupCount
    UNION ALL SELECT 28530,64449,7,7
    UNION ALL SELECT 28537,64463,1,1
    UNION ALL SELECT 28540,64465,1,1
    UNION ALL SELECT 28610,64586,6,6
    UNION ALL SELECT 28625,64587,10,10
    UNION ALL SELECT 28631,64664,1,1
    UNION ALL SELECT 28701,64675,5,5
    UNION ALL SELECT 28837,66052,5,5
    UNION ALL SELECT 28840,65903,7,0
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.RequiredCount
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.CleanupCount
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0
  AND (route.CleanupCount>0 OR (q.FlagsEx & 1)=0);

COMMIT;
