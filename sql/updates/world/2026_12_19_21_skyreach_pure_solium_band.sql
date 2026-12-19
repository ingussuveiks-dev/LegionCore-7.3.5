-- A qualifying High Sage Viryx corpse provides the quest band on the first kill.
UPDATE `creature_loot_template` SET `Chance`=100
WHERE `Entry`=76266 AND `Item`=114780 AND `Currency`=0 AND `Reference`=0
  AND ABS(`Chance`-1.315)<0.0001 AND `QuestRequired`=1 AND `LootMode`=7
  AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;
