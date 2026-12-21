-- Clear quest-only shells on abandoning the released collection quest.
UPDATE `quest_template` SET `ItemDrop1` = 49062, `ItemDropQuantity1` = 5
WHERE `ID` = 14258 AND `ItemDrop1` IN (0, 49062);

-- Restore the Legion 7.3.5 disable for the deprecated repeat turn-in.
INSERT IGNORE INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`)
SELECT 1, 14259, 0, '', '', 'Deprecated quest: More Mortars, More!'
FROM `quest_template` WHERE `ID` = 14259 AND (`Flags` & 16384) = 16384;
