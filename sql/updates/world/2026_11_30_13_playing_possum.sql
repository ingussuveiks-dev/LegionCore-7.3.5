-- The Pommel and Playing Possum Technique belong to the same active attempt.
UPDATE quest_template AS q
SET q.ItemDrop1=5519,q.ItemDropQuantity1=1
WHERE q.ID=26478 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0 AND q.ItemDrop2=46720 AND q.StartItem=46720
  AND EXISTS (SELECT 1 FROM quest_objectives AS o WHERE o.QuestID=q.ID AND o.ID=251982 AND o.Type=1 AND o.ObjectID=5519 AND o.Amount=1)
  AND EXISTS (SELECT 1 FROM gameobject AS g JOIN gameobject_template AS t ON t.entry=g.id
     WHERE g.guid=36593 AND g.id=195111 AND g.map=1 AND g.zoneId=331 AND t.type=3 AND t.Data0=43 AND t.Data1=195111)
  AND EXISTS (SELECT 1 FROM gameobject_loot_template AS l WHERE l.Entry=195111 AND l.Item=5519 AND l.QuestRequired=1);
