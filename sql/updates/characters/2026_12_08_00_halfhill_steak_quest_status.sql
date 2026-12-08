START TRANSACTION;

-- Before objective 270891 was restored, the cart alone could mark 33026 complete.
-- Reopen affected active logs so the native quest loot filter can supply steaks.
UPDATE `character_queststatus` AS `quest_status`
LEFT JOIN `character_queststatus_objectives` AS `steaks`
    ON `steaks`.`guid` = `quest_status`.`guid`
   AND `steaks`.`quest` = `quest_status`.`quest`
   AND `steaks`.`objective` = 0
LEFT JOIN `character_queststatus_rewarded` AS `reward`
    ON `reward`.`guid` = `quest_status`.`guid`
   AND `reward`.`quest` = `quest_status`.`quest`
SET `quest_status`.`status` = 3
WHERE `quest_status`.`quest` = 33026
  AND `quest_status`.`status` = 1
  AND COALESCE(`steaks`.`data`, 0) < 50
  AND `reward`.`guid` IS NULL;

COMMIT;