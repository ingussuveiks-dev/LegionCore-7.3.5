START TRANSACTION;

-- Let native quest abandonment remove the collected quest-only items.
-- Raptor Scraps and Teegan's People are faction-exclusive and use the same hides.
UPDATE `quest_template` q
JOIN (
    SELECT 24513 AS QuestID, 49771 AS ItemID, 2 AS Quantity
    UNION ALL SELECT 24514,49772,8
    UNION ALL SELECT 24551,49850,10
    UNION ALL SELECT 24571,49876,4
    UNION ALL SELECT 24574,49883,1
    UNION ALL SELECT 24620,49946,1
    UNION ALL SELECT 24621,49947,1
    UNION ALL SELECT 24634,50054,1
    UNION ALL SELECT 24956,52036,1
    UNION ALL SELECT 25000,49772,8
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

COMMIT;
