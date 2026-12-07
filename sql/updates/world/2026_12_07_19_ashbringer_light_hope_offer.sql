-- Hope's End Maxwell offers the Ashbringer return after The Search for the Highlord.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 38376
WHERE `ID` = 42811 AND `PrevQuestID` = 0 AND `NextQuestID` = 38566
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id` = 91144 AND `quest` = 42811);

-- Keep the generic return on the other questgivers and retain existing turn-ins.
DELETE FROM `creature_queststarter`
WHERE `id` = 91144 AND `quest` = 38576
  AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID` = 42811 AND `PrevQuestID` = 38376);
