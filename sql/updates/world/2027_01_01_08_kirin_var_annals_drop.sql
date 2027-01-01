-- Restore the guaranteed 7.3.5 quest drop from Battle-Mage Dathric.
UPDATE `creature_loot_template`
SET `Chance`=100
WHERE `Entry`=19543 AND `Item`=29331 AND `QuestRequired`=1 AND `LootMode`=0
  AND `MinCount`=1 AND `MaxCount`=1 AND ABS(`Chance`-64.829)<0.0001;
