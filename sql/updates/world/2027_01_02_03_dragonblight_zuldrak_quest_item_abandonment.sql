START TRANSACTION;

-- Register the original Dragonblight and Zul'Drak corpse-loot objectives for abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 12254 AS QuestID, 37350 AS ItemID, 1 AS Quantity
    UNION ALL SELECT 12269,37411,10
    UNION ALL SELECT 12285,37565,1
    UNION ALL SELECT 12458,37882,3
    UNION ALL SELECT 12464,37565,1
    UNION ALL SELECT 12553,38514,5
    UNION ALL SELECT 12554,38521,1
    UNION ALL SELECT 12609,38610,7
    UNION ALL SELECT 12610,38620,7
    UNION ALL SELECT 12639,38681,7
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
