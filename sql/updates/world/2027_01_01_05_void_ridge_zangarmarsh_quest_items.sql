START TRANSACTION;

-- Register the original corpse-loot objectives for native abandonment.
-- Void Ridge drops up to three shards at once. Zero clears the full quest stack.
UPDATE `quest_template` q
JOIN (
    SELECT 9728 AS QuestID, 24280 AS ItemID, 30 AS Quantity
    UNION ALL SELECT 9830,24485,6
    UNION ALL SELECT 9842,24493,10
    UNION ALL SELECT 9846,24497,10
    UNION ALL SELECT 9896,25448,1
    UNION ALL SELECT 9898,25448,1
    UNION ALL SELECT 10230,28562,1
    UNION ALL SELECT 10294,29161,40
    UNION ALL SELECT 10450,30327,12
    UNION ALL SELECT 10834,31529,1
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=CASE WHEN route.QuestID=10294 THEN 0 ELSE route.Quantity END
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
