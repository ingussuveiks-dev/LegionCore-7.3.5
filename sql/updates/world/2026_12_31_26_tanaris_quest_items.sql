START TRANSACTION;

-- Register the original corpse loot for native quest abandonment.
-- The two Filling Our Pockets quests require removal of extra booty.
-- A registered drop with a zero cleanup quantity uses the native cleanup for the whole stack.
UPDATE `quest_template` q
JOIN (
    SELECT 24931 AS QuestID, 51793 AS ItemID, 5 AS RequiredCount, 5 AS CleanupCount
    UNION ALL SELECT 24933,51778,6,6
    UNION ALL SELECT 25021,52064,6,6
    UNION ALL SELECT 25025,52069,1,1
    UNION ALL SELECT 25026,52072,6,6
    UNION ALL SELECT 25063,52282,1,1
    UNION ALL SELECT 25065,52281,1,1
    UNION ALL SELECT 25068,52284,5,5
    UNION ALL SELECT 25541,54829,20,0
    UNION ALL SELECT 26887,54829,20,0
) route ON route.QuestID=q.ID
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=route.ItemID AND o.Amount=route.RequiredCount
SET q.ItemDrop1=route.ItemID, q.ItemDropQuantity1=route.CleanupCount
WHERE q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0
  AND (route.CleanupCount>0 OR (q.Flags & 33554432)<>0);

COMMIT;
