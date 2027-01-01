-- The mixture uses tainted meat from the quest-only helboar loot tables.
-- Admit a fresh supply after each use and remove both meat items on abandonment.
UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.QuestID=q.ID AND o.Type=1 AND o.ObjectID=23248 AND o.Amount=8
SET q.ItemDrop1=23270, q.ItemDropQuantity1=8, q.ItemDrop2=23248, q.ItemDropQuantity2=8
WHERE q.ID=9361 AND q.StartItem=23268 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0
  AND q.ItemDrop2=0 AND q.ItemDropQuantity2=0 AND q.ItemDrop3=0 AND q.ItemDrop4=0;
