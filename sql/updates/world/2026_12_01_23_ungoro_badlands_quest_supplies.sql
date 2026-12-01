-- Leave the placed models and normal Opening locks intact.
UPDATE `gameobject_template` SET `Data8`=24701 WHERE `entry` IN(202158,202159,202160)
AND `type`=3 AND `Data1`=27848 AND `Data8`=0;
UPDATE `gameobject_loot_template` SET `QuestRequired`=1 WHERE `Entry`=27848 AND `Item`=50443;

-- These items only serve these collection quests. Quantity zero uses the native full-stack cleanup.
UPDATE `quest_template` SET `ItemDrop1`=50443,`ItemDropQuantity1`=0 WHERE `ID`=24701 AND `ItemDrop1`=0;
UPDATE `quest_template` SET `ItemDrop1`=62544,`ItemDropQuantity1`=0,`ItemDrop2`=62547,`ItemDropQuantity2`=0
WHERE `ID` IN (27825,27879) AND `ItemDrop1`=0 AND `ItemDrop2`=0;
