-- The original post-encounter Corrupted Blood container holds its quest item.
UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=55078 AND `Item`=114240 AND `Currency`=0 AND `Reference`=0
  AND ABS(`Chance`-99.8123)<0.0001 AND `QuestRequired`=1 AND `LootMode`=6
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;
