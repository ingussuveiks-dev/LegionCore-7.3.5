START TRANSACTION;

-- Register the original corpse-loot objectives for native abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 12175 AS QuestID, 37010 AS ItemID, 3 AS Quantity
    UNION ALL SELECT 12176,37020,6
    UNION ALL SELECT 12183,37035,1
    UNION ALL SELECT 12201,37035,1
    UNION ALL SELECT 12207,37199,6
    UNION ALL SELECT 12219,37199,6
    UNION ALL SELECT 12222,37229,3
    UNION ALL SELECT 12229,37251,8
    UNION ALL SELECT 12246,37251,8
    UNION ALL SELECT 12256,37229,3
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
