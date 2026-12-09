-- Meatgut accepts another stack of Hearty Soup Bones after each reward.
UPDATE `quest_template_addon` AS `addon`
JOIN `quest_template` AS `quest` ON `quest`.`ID`=`addon`.`ID`
JOIN `quest_objectives` AS `objective` ON `objective`.`QuestID`=`quest`.`ID` AND `objective`.`ID`=274205
SET `addon`.`SpecialFlags`=`addon`.`SpecialFlags` | 1
WHERE `addon`.`ID`=35928 AND `quest`.`QuestType`=0
  AND `objective`.`Type`=1 AND `objective`.`ObjectID`=113578 AND `objective`.`Amount`=20;
