-- The only Ran Bloodtooth's Skull source gives the original guaranteed quest drop.
START TRANSACTION;
UPDATE creature_loot_template AS l
SET l.Chance=100
WHERE l.Entry=3696 AND l.Item=5388 AND l.Reference=0 AND l.QuestRequired=1
  AND l.GroupId=0 AND l.MinCount=1 AND l.MaxCount=1 AND l.Chance BETWEEN 97.6001 AND 97.6003
  AND EXISTS (SELECT 1 FROM creature AS c JOIN creature_template AS t ON t.entry=c.id
    WHERE c.guid=112499 AND c.id=3696 AND c.map=1 AND c.zoneId=331 AND c.areaId=2357 AND t.lootid=l.Entry)
  AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=256981 AND QuestID=26481 AND Type=1 AND ObjectID=5388 AND Amount=1);

-- Abandoning A New Adornment removes the temporary skull and keeps the previously earned Rod.
UPDATE quest_template AS q
SET q.ItemDrop1=5388,q.ItemDropQuantity1=1
WHERE q.ID=26481 AND q.StartItem=0 AND q.ItemDrop1=0 AND q.ItemDropQuantity1=0 AND q.ItemDrop2=0
  AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=256981 AND QuestID=q.ID AND Type=1 AND ObjectID=5388 AND Amount=1)
  AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=256982 AND QuestID=q.ID AND Type=1 AND ObjectID=46739 AND Amount=1);
COMMIT;
