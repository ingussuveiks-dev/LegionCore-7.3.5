START TRANSACTION;

UPDATE quest_template_addon
SET RewardMailTemplateID = 407, RewardMailTitle = 'Payroll Adjustment', RewardMailDelay = 7200, ExclusiveGroup = 37516
WHERE ID IN (37516, 37517) AND RewardMailTemplateID = 0 AND ExclusiveGroup = 0;

INSERT IGNORE INTO mail_loot_template (Entry, Item, Chance, QuestRequired, LootMode, GroupId, MinCount, MaxCount)
VALUES (407, 119128, 100, 0, 1, 0, 1, 1);

COMMIT;
