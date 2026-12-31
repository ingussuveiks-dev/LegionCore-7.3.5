START TRANSACTION;

-- Register the original corpse loot for native quest abandonment.
-- Get The Centipaarty Started uses the remove-extra flag and drops two-item bundles.
-- Both faction variants of Horn of the Traitor use the same quest-only horn.
UPDATE `quest_template` q
JOIN (
    SELECT 24957 AS QuestID, 52041 AS ItemID, 20 AS RequiredCount, 0 AS CleanupCount
    UNION ALL SELECT 25521,54856,6,6
    UNION ALL SELECT 25522,54855,1,1
    UNION ALL SELECT 25873,56139,1,1
    UNION ALL SELECT 25874,56139,1,1
    UNION ALL SELECT 25934,56224,1,1
    UNION ALL SELECT 25935,56223,6,6
    UNION ALL SELECT 28045,62911,8,8
    UNION ALL SELECT 28087,62924,8,8
    UNION ALL SELECT 28125,63035,10,10
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.RequiredCount
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.CleanupCount
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0
  AND (route.CleanupCount>0 OR (q.Flags & 33554432)<>0);

COMMIT;
