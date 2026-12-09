-- Greezlex offers his two errands after the arrival at the missing caravan.
START TRANSACTION;

UPDATE `quest_template_addon` AS `addon`
JOIN `creature_queststarter` AS `starter` ON `starter`.`quest`=`addon`.`ID` AND `starter`.`id`=79312
SET `addon`.`PrevQuestID`=34598
WHERE `addon`.`ID` IN (34514,34515) AND `addon`.`PrevQuestID`=0;

-- Keep the original cage interaction, flare and captive script.
UPDATE `gameobject_template` SET `Data1`=34515
WHERE `entry`=230115 AND `type`=10 AND `Data0`=1691 AND `Data1`=0 AND `Data10`=130873;

COMMIT;
