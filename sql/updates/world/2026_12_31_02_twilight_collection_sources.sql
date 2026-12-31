START TRANSACTION;

-- Each item belongs to a single collection quest. Keep the original pickup and delivery quantities.
UPDATE `quest_template` q
JOIN (
    SELECT 27515 AS QuestID, 61319 AS ItemID, 8 AS Quantity
    UNION ALL SELECT 27586,61634,8
    UNION ALL SELECT 27647,62317,1
    UNION ALL SELECT 27649,62327,6
    UNION ALL SELECT 27742,62331,6
    UNION ALL SELECT 27814,62511,8
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.Quantity
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.Quantity
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;

-- Matching 7.3.5 loot rows guarantee one quest item per eligible shell or cask.
UPDATE `gameobject_loot_template` l
JOIN `gameobject_template` g ON g.Data1=l.Entry AND g.type=3
SET l.Chance=100
WHERE l.Currency=0 AND l.Reference=0 AND l.QuestRequired=1 AND l.LootMode=1
  AND l.GroupId=0 AND l.MinCount=1 AND l.MaxCount=1
  AND ((g.entry=205823 AND l.Entry=205823 AND l.Item=61634 AND ABS(l.Chance-99.6541)<0.00005)
    OR (g.entry=206199 AND l.Entry=35331 AND l.Item=62327 AND ABS(l.Chance-99.6785)<0.00005));

COMMIT;
