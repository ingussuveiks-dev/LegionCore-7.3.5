START TRANSACTION;

-- Register Dragonblight's original corpse-loot objectives for quest abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 11958 AS QuestID, 35686 AS ItemID, 6 AS Quantity
    UNION ALL SELECT 12016,35831,1
    UNION ALL SELECT 12045,36728,4
    UNION ALL SELECT 12046,36729,12
    UNION ALL SELECT 12048,36736,8
    UNION ALL SELECT 12056,36741,1
    UNION ALL SELECT 12148,36854,1
    UNION ALL SELECT 12167,36957,5
    UNION ALL SELECT 12188,37121,10
    UNION ALL SELECT 12230,37248,6
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
