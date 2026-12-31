START TRANSACTION;

UPDATE `quest_template` q
JOIN (
    SELECT 26788 AS QuestID, 60337 AS ItemID, 10 AS Quantity
    UNION ALL SELECT 27177, 60857, 8
    UNION ALL SELECT 27538, 60337, 10
    UNION ALL SELECT 27750, 62324, 10
    UNION ALL SELECT 27753, 62324, 10
    UNION ALL SELECT 28149, 63085, 1
    UNION ALL SELECT 28166, 63107, 1
    UNION ALL SELECT 28597, 64585, 10
    UNION ALL SELECT 28862, 62324, 10
    UNION ALL SELECT 28873, 62324, 10
) route ON route.QuestID = q.ID
JOIN `quest_objectives` o ON o.QuestID = q.ID AND o.Type = 1 AND o.ObjectID = route.ItemID AND o.Amount = route.Quantity
SET q.ItemDrop1 = route.ItemID, q.ItemDropQuantity1 = route.Quantity
WHERE q.StartItem = 0 AND q.ItemDrop1 = 0 AND q.ItemDropQuantity1 = 0
  AND q.ItemDrop2 = 0 AND q.ItemDrop3 = 0 AND q.ItemDrop4 = 0;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.QuestID = q.ID AND o.Type = 1 AND o.ObjectID = 63089 AND o.Amount = 5
SET q.ItemDrop2 = 63089, q.ItemDropQuantity2 = 5
WHERE q.ID = 28149 AND q.StartItem = 0 AND q.ItemDrop1 = 63085 AND q.ItemDropQuantity1 = 1
  AND q.ItemDrop2 = 0 AND q.ItemDropQuantity2 = 0 AND q.ItemDrop3 = 0 AND q.ItemDrop4 = 0;

UPDATE `quest_template` q
JOIN `quest_objectives` roses ON roses.QuestID = q.ID AND roses.Type = 1 AND roses.ObjectID = 62545 AND roses.Amount = 1
JOIN `quest_objectives` hammer ON hammer.QuestID = q.ID AND hammer.Type = 1 AND hammer.ObjectID = 62546 AND hammer.Amount = 1
JOIN `quest_objectives` doll ON doll.QuestID = q.ID AND doll.Type = 1 AND doll.ObjectID = 62543 AND doll.Amount = 1
SET q.ItemDrop1 = 62545, q.ItemDropQuantity1 = 1, q.ItemDrop2 = 62546, q.ItemDropQuantity2 = 1,
    q.ItemDrop3 = 62543, q.ItemDropQuantity3 = 1
WHERE q.ID = 27805 AND q.StartItem = 0
  AND q.ItemDrop1 = 0 AND q.ItemDrop2 = 0 AND q.ItemDrop3 = 0 AND q.ItemDrop4 = 0
  AND q.ItemDropQuantity1 = 0 AND q.ItemDropQuantity2 = 0 AND q.ItemDropQuantity3 = 0;

-- This one active loot table is shared by the four Wildhammer food quests.
UPDATE `gameobject_loot_template` l
JOIN `gameobject_template` g ON g.entry = 206289 AND g.type = 3 AND g.Data1 = l.Entry
SET l.QuestRequired = 1
WHERE l.Entry = 35330 AND l.Item = 62324 AND l.Currency = 0 AND l.Reference = 0
  AND l.Chance = 100 AND l.QuestRequired = 0 AND l.LootMode = 1 AND l.GroupId = 0 AND l.MinCount = 1 AND l.MaxCount = 1;

-- The matching 7.3.5 sources yield one quest item per successful interaction.
UPDATE `gameobject_loot_template` l
JOIN `gameobject_template` g ON g.type = 3 AND g.Data1 = l.Entry
SET l.Chance = 100
WHERE l.Currency = 0 AND l.Reference = 0 AND l.QuestRequired = 1 AND l.LootMode = 1
  AND l.GroupId = 0 AND l.MinCount = 1 AND l.MaxCount = 1
  AND ((g.entry = 204880 AND l.Entry = 31293 AND l.Item = 60337 AND ABS(l.Chance - 99.7032) < 0.00005)
    OR (g.entry = 205250 AND l.Entry = 205250 AND l.Item = 60857 AND ABS(l.Chance - 99.7238) < 0.00005)
    OR (g.entry = 206408 AND l.Entry = 35469 AND l.Item = 62545 AND ABS(l.Chance - 99.7230) < 0.00005)
    OR (g.entry = 206410 AND l.Entry = 35468 AND l.Item = 62543 AND ABS(l.Chance - 99.7179) < 0.00005)
    OR (g.entry = 206411 AND l.Entry = 35467 AND l.Item = 62546 AND ABS(l.Chance - 99.7199) < 0.00005)
    OR (g.entry = 206786 AND l.Entry = 206786 AND l.Item = 63085 AND ABS(l.Chance - 99.6075) < 0.00005));

COMMIT;
