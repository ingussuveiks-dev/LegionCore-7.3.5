START TRANSACTION;

-- Register the original corpse loot for native quest abandonment.
-- Eating Damnation keeps its separately provided Gordawg item.
UPDATE `quest_template` q
JOIN (
    SELECT 9815 AS QuestID, 24469 AS ItemID, 5 AS Quantity, 0 AS ProvidedItem
    UNION ALL SELECT 9821,24473,10,24475
    UNION ALL SELECT 9851,24496,1,0
    UNION ALL SELECT 9852,24505,1,0
    UNION ALL SELECT 9856,24513,1,0
    UNION ALL SELECT 9859,24523,1,0
    UNION ALL SELECT 9863,24542,10,0
    UNION ALL SELECT 9867,24543,1,0
    UNION ALL SELECT 9946,25590,1,0
    UNION ALL SELECT 10109,27807,3,0
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=route.ProvidedItem AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
