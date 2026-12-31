START TRANSACTION;

-- Register each corpse-loot objective for the native abandonment handler.
UPDATE `quest_template` q
JOIN (
    SELECT 10016 AS QuestID, 25807 AS ItemID, 12 AS Quantity
    UNION ALL SELECT 10018,25812,12
    UNION ALL SELECT 10456,30184,4
    UNION ALL SELECT 10487,30174,4
    UNION ALL SELECT 10617,30791,8
    UNION ALL SELECT 10618,30792,12
    UNION ALL SELECT 10632,30798,5
    UNION ALL SELECT 10671,30840,5
    UNION ALL SELECT 10717,31119,5
    UNION ALL SELECT 10851,31651,5
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
