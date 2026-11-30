-- These are quest-gated sources. All-player observed frequencies are not the
-- per-eligible-player rolls. Retain the normal Walden rate from the older data.
START TRANSACTION;

UPDATE `creature_loot_template` SET `Chance`=10
WHERE `Entry`=46963 AND `Item`=60881 AND ABS(`Chance`-1.8104)<0.0001
  AND `QuestRequired`=1 AND `Reference`=0 AND `Currency`=0 AND `LootMode`=1
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

UPDATE `creature_loot_template` SET `Chance`=100
WHERE `Entry`=46964 AND `Item`=60882 AND ABS(`Chance`-2.0284)<0.0001
  AND `QuestRequired`=1 AND `Reference`=0 AND `Currency`=0 AND `LootMode`=1
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=34671 AND `Item`=60873 AND ABS(`Chance`-85.5063)<0.0001
  AND `QuestRequired`=1 AND `Reference`=0 AND `Currency`=0 AND `LootMode`=1
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

COMMIT;
