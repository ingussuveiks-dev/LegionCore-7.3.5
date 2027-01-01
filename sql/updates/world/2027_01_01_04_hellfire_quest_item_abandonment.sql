START TRANSACTION;

-- Register the existing corpse-loot objectives for native abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 9351 AS QuestID, 23218 AS ItemID, 10 AS Quantity
    UNION ALL SELECT 9356,23239,12
    UNION ALL SELECT 9366,23269,6
    UNION ALL SELECT 9372,23336,6
    UNION ALL SELECT 9381,23387,8
    UNION ALL SELECT 9387,29113,5
    UNION ALL SELECT 9396,23483,4
    UNION ALL SELECT 9420,23588,8
    UNION ALL SELECT 9424,23589,10
    UNION ALL SELECT 9490,23687,1
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
