-- The original Oso chest row always gives its one quest-only Iron Pommel.
UPDATE gameobject_loot_template AS l
SET l.Chance=100
WHERE l.Entry=195111 AND l.Item=5519 AND l.Reference=0 AND l.QuestRequired=1
  AND l.GroupId=0 AND l.MinCount=1 AND l.MaxCount=1 AND l.Chance BETWEEN 99.6254 AND 99.6256
  AND EXISTS (SELECT 1 FROM gameobject AS g JOIN gameobject_template AS t ON t.entry=g.id
     WHERE g.guid=36593 AND g.id=195111 AND g.map=1 AND g.zoneId=331 AND t.type=3 AND t.Data0=43 AND t.Data1=l.Entry)
  AND EXISTS (SELECT 1 FROM quest_objectives AS o WHERE o.ID=251982 AND o.QuestID=26478 AND o.Type=1 AND o.ObjectID=l.Item AND o.Amount=1);
