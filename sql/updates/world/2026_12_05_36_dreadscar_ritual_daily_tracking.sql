-- TDB 735.00 records 42481 as an objective-free daily tracking quest.
-- The earlier public quest data had Hunter criteria, a return objective and a normal quest ender.
DELETE FROM `quest_objectives` WHERE `QuestID`=42481
  AND ((`ID`=284397 AND `Type`=14 AND `ObjectID`=48430) OR (`ID`=285133 AND `Type`=0 AND `ObjectID`=109874 AND `Flags`=4));
DELETE FROM `creature_questender` WHERE `id`=102940 AND `quest`=42481;
UPDATE `quest_template_addon` SET `NextQuestID`=0,`SpecialFlags`=1
WHERE `ID`=42481 AND `NextQuestID` IN (0,42519) AND `SpecialFlags`=0;
UPDATE `quest_template`
SET `QuestLevel`=0,`MinLevel`=0,`QuestSortID`=0,`QuestInfoID`=0,`RewardNextQuest`=0,`RewardXPDifficulty`=0,
    `RewardMoney`=0,`RewardMoneyDifficulty`=0,`Flags`=33559552,`FlagsEx`=0,`VerifiedBuild`=24330
WHERE `ID`=42481 AND `Flags`=37748744 AND `FlagsEx`=8192 AND `VerifiedBuild`=21287;
