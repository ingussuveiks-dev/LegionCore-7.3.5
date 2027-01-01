START TRANSACTION;

-- Register only the existing collection objectives on untouched quest templates.
UPDATE `quest_template` q
JOIN (
    SELECT 9349 AS QuestID, 23217 AS ItemID, 12 AS Quantity
    UNION ALL SELECT 9708,24238,15
    UNION ALL SELECT 9709,24240,10
    UNION ALL SELECT 9769,24372,8
    UNION ALL SELECT 9790,24372,8
    UNION ALL SELECT 10022,25837,1
    UNION ALL SELECT 10023,25837,1
    UNION ALL SELECT 10484,30157,12
    UNION ALL SELECT 10485,30158,1
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
