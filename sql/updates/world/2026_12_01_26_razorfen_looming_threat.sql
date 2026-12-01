-- The Cataclysm Coldbringer encounter was retired before Legion.
-- Keep both outdoor introductions and the independent Legion offers at Koristrasza.
UPDATE `quest_template` SET `RewardNextQuest`=0 WHERE `ID` IN (27062,27063) AND `RewardNextQuest`=27009;
UPDATE `quest_template_addon` SET `NextQuestID`=0 WHERE `ID` IN (27062,27063) AND `NextQuestID`=27009;
DELETE FROM `creature_questender` WHERE `id`=44837 AND `quest` IN (27062,27063);
INSERT IGNORE INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`)
VALUES (1,27009,0,'','','Deprecated quest: The Coldbringer (removed in 6.0.2)');
