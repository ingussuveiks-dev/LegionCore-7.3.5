-- The Legion English locale identifies Kranosh (88705) and Terga Earthbreaker (72939).
START TRANSACTION;

DELETE FROM `creature_queststarter`
WHERE (`id` = 3326 AND `quest` = 28459) OR (`id` = 3344 AND `quest` = 28465);
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
VALUES (88705, 28459), (72939, 28465);

DELETE FROM `creature_questender`
WHERE (`id` = 3326 AND `quest` IN (28299, 28459))
   OR (`id` = 3344 AND `quest` IN (28301, 28465));

UPDATE `quest_template` AS `base`
INNER JOIN `quest_template_locale` AS `native` ON `native`.`ID` = `base`.`ID` AND `native`.`locale` = 'enUS'
SET `base`.`LogTitle` = `native`.`LogTitle`,
    `base`.`LogDescription` = `native`.`LogDescription`,
    `base`.`QuestDescription` = `native`.`QuestDescription`,
    `base`.`QuestCompletionLog` = `native`.`QuestCompletionLog`
WHERE `base`.`ID` IN (28299, 28301) AND `native`.`VerifiedBuild` = 26124;

UPDATE `quest_template`
SET `QuestCompletionLog` = REPLACE(`QuestCompletionLog`, 'Zevrost', 'Kranosh')
WHERE `ID` = 28459;

UPDATE `quest_template`
SET `QuestCompletionLog` = REPLACE(`QuestCompletionLog`, 'Gress Ragefist', 'Grezz Ragefist')
WHERE `ID` = 28457;

COMMIT;
