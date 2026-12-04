START TRANSACTION;

-- Malygos publishes different Heart of Magic chests for the native 10/25-player modes.
UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=26859 AND `Item`=44650 AND `QuestRequired`=1 AND `LootMode`=1;

DELETE FROM `gameobject_loot_template`
WHERE `Entry`=26859 AND `Item`=44651 AND `QuestRequired`=1 AND `LootMode`=2;

COMMIT;
