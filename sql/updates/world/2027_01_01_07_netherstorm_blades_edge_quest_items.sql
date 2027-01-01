START TRANSACTION;

-- Register the original corpse and object loot for native abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 10199 AS QuestID, 28417 AS ItemID, 5 AS Quantity
    UNION ALL SELECT 10262,29209,10
    UNION ALL SELECT 10300,29216,4
    UNION ALL SELECT 10312,29331,1
    UNION ALL SELECT 10342,29464,5
    UNION ALL SELECT 10433,29801,10
    UNION ALL SELECT 10437,29822,8
    UNION ALL SELECT 10510,30315,5
    UNION ALL SELECT 10715,31132,7
    UNION ALL SELECT 10799,31132,7
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
