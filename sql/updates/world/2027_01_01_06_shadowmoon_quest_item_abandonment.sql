START TRANSACTION;

-- Register the original quest-only drops for native abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 10568 AS QuestID, 30596 AS ItemID, 12 AS Quantity
    UNION ALL SELECT 10571,30649,1
    UNION ALL SELECT 10589,30695,1
    UNION ALL SELECT 10604,30695,1
    UNION ALL SELECT 10660,30819,8
    UNION ALL SELECT 10661,30819,8
    UNION ALL SELECT 10673,30851,1
    UNION ALL SELECT 10678,30851,1
    UNION ALL SELECT 10683,30596,12
    UNION ALL SELECT 10684,30649,1
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
