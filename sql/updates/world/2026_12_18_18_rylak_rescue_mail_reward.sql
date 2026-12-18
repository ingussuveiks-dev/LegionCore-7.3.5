START TRANSACTION;
INSERT INTO `mail_loot_template`
    (`Entry`, `Item`, `Chance`, `LootMode`, `MinCount`, `MaxCount`, `Comment`) VALUES
    (34450, 119130, 100, 1, 1, 1, 'Rylak Rescue - Pile of Blackfuse Shredder Scrap')
ON DUPLICATE KEY UPDATE `Chance` = 100, `LootMode` = 1, `MinCount` = 1, `MaxCount` = 1;

UPDATE `quest_template_addon`
SET `RewardMailTemplateID` = 34450, `RewardMailDelay` = 0, `RewardMailTitle` = 'Useless Goblin Inventions'
WHERE `ID` = 34450 AND `RewardMailTemplateID` IN (0, 34450);
COMMIT;
