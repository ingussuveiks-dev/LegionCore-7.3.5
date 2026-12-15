-- The original DeGauza actor speaks at each of Brinebeard's release phases.
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Sound`, `BroadcastTextID`, `comment`)
SELECT 102256, `line`.`GroupID`, 0, '', 12, 0, 100, `line`.`Emote`, `line`.`Sound`, `line`.`BroadcastTextID`, 'First Mate DeGauza - Brinebeard release'
FROM (
    SELECT 0 AS `GroupID`, 396 AS `Emote`, 63677 AS `Sound`, 104514 AS `BroadcastTextID`
    UNION ALL SELECT 1, 153, 63679, 104516
) AS `line`
WHERE NOT EXISTS (
    SELECT 1 FROM `creature_text` AS `text`
    WHERE `text`.`CreatureID` = 102256 AND `text`.`GroupID` = `line`.`GroupID`
);
