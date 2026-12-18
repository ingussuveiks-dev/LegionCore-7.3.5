UPDATE `creature_template` SET `ScriptName` = 'npc_to_catch_a_spy' WHERE `entry` IN (68526, 68537, 68539, 68540);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 32381 AND `OptionID` BETWEEN 0 AND 5;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`) VALUES
  (32381, 0, 0, '', 70225, 26972), (32381, 1, 0, '', 70226, 26972), (32381, 2, 0, '', 70228, 26972),
  (32381, 3, 0, '', 70231, 26972), (32381, 4, 0, '', 70232, 26972), (32381, 5, 0, '', 70233, 26972);

UPDATE `quest_template` SET `ItemDrop1` = 92977, `ItemDropQuantity1` = 1, `RewardNextQuest` = 32426 WHERE `ID` = 32381;
UPDATE `quest_template` SET `RewardNextQuest` = 0 WHERE `ID` = 32426 AND `RewardNextQuest` = 32426;
UPDATE `quest_template_addon` SET `PrevQuestID` = 32381, `NextQuestID` = 0 WHERE `ID` = 32426;
