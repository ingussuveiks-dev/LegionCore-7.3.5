START TRANSACTION;

-- Register the original corpse loot for native quest abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 844 AS QuestID, 5087 AS ItemID, 7 AS Quantity
    UNION ALL SELECT 845,5086,4
    UNION ALL SELECT 850,5022,1
    UNION ALL SELECT 851,5023,1
    UNION ALL SELECT 852,5025,1
    UNION ALL SELECT 855,5030,10
    UNION ALL SELECT 865,46850,1
    UNION ALL SELECT 867,5064,6
    UNION ALL SELECT 876,5067,1
    UNION ALL SELECT 903,5096,5
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
