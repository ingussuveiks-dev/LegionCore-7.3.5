-- The Iron Shaft and Wooden Key are temporary inputs to the same accepted quest.
UPDATE quest_template AS q
SET q.ItemDrop1=5464,q.ItemDropQuantity1=1
WHERE q.ID=26477 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0 AND q.ItemDrop2=5475
  AND EXISTS (SELECT 1 FROM quest_objectives AS o WHERE o.QuestID=q.ID AND o.ID=251974 AND o.Type=1 AND o.ObjectID=5464 AND o.Amount=1)
  AND EXISTS (SELECT 1 FROM gameobject AS g JOIN gameobject_template AS t ON t.entry=g.id
     WHERE g.guid=36093 AND g.id=19022 AND g.map=1 AND g.zoneId=331 AND t.type=3 AND t.Data0=89 AND t.Data1=19022)
  AND EXISTS (SELECT 1 FROM gameobject_loot_template AS l WHERE l.Entry=19022 AND l.Item=5464 AND l.QuestRequired=1)
  AND EXISTS (SELECT 1 FROM creature_loot_template AS l WHERE l.Entry=3834 AND l.Item=5475 AND l.QuestRequired=1);
