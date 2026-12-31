START TRANSACTION;

-- Register the original corpse loot for native quest abandonment.
-- Fletch Me Some Plumage has the remove-extra flag and drops in bundles of up to six.
UPDATE `quest_template` q
JOIN (
    SELECT 14251 AS QuestID, 49026 AS ItemID, 15 AS RequiredCount, 15 AS CleanupCount
    UNION ALL SELECT 14252,49030,15,15
    UNION ALL SELECT 14253,49032,25,0
    UNION ALL SELECT 14325,49170,5,5
    UNION ALL SELECT 14339,49195,3,3
    UNION ALL SELECT 14378,49221,1,1
    UNION ALL SELECT 14379,49222,7,7
    UNION ALL SELECT 25741,55280,10,10
    UNION ALL SELECT 26060,56796,1,1
    UNION ALL SELECT 26061,56797,6,6
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.RequiredCount
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.CleanupCount
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0
  AND (route.CleanupCount>0 OR (q.Flags & 33554432)<>0);

COMMIT;
