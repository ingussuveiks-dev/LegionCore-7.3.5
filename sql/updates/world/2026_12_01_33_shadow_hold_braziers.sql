-- Dying Knowledge was an unavailable PTR quest. Andalar offers the active quest directly.
START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID` = 0
WHERE `ID` = 28126 AND `PrevQuestID` = 29029;

UPDATE `quest_template` SET `RewardNextQuest` = 0
WHERE `ID` = 29029 AND `RewardNextQuest` = 28126;

DELETE FROM `creature_questender` WHERE `id` = 51664 AND `quest` = 29029;

INSERT IGNORE INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
VALUES (1, 29029, 0, '', '', 'Dying Knowledge was an unavailable Cataclysm PTR quest');

COMMIT;
