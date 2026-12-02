-- Restore the four emergency-shutdown choices and the matching 26972 console messages.
START TRANSACTION;

UPDATE `gossip_menu_option` SET `ActionMenuID`=0
WHERE `MenuID`=8036 AND `OptionID`=0 AND `OptionBroadcastTextID`=18119 AND `ActionMenuID`=8036;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(14,8036,9922,0,0,2,0,29366,1,0,1,0,'','Bnaar: missing carried access crystal'),
(14,8036,10045,0,0,2,0,29366,1,0,0,0,'','Bnaar: carried access crystal'),
(14,8113,9922,0,0,2,0,29396,1,0,1,0,'','Coruu: missing carried access crystal'),
(14,8113,10045,0,0,2,0,29396,1,0,0,0,'','Coruu: carried access crystal'),
(14,8115,9922,0,0,2,0,29397,1,0,1,0,'','Duro: missing carried access crystal'),
(14,8115,10045,0,0,2,0,29397,1,0,0,0,'','Duro: carried access crystal'),
(14,8116,9922,0,0,2,0,29411,1,0,1,0,'','Ara: missing carried access crystal'),
(14,8116,10045,0,0,2,0,29411,1,0,0,0,'','Ara: carried access crystal'),
(15,8036,0,0,0,9,0,10299,0,0,0,0,'','Bnaar: active Aldor quest'),
(15,8036,0,0,0,2,0,29366,1,0,0,0,'','Bnaar: Aldor crystal'),
(15,8036,0,0,1,9,0,10329,0,0,0,0,'','Bnaar: active Scryer quest'),
(15,8036,0,0,1,2,0,29366,1,0,0,0,'','Bnaar: Scryer crystal'),
(15,8113,0,0,0,9,0,10321,0,0,0,0,'','Coruu: active Aldor quest'),
(15,8113,0,0,0,2,0,29396,1,0,0,0,'','Coruu: Aldor crystal'),
(15,8113,0,0,1,9,0,10330,0,0,0,0,'','Coruu: active Scryer quest'),
(15,8113,0,0,1,2,0,29396,1,0,0,0,'','Coruu: Scryer crystal'),
(15,8115,0,0,0,9,0,10322,0,0,0,0,'','Duro: active Aldor quest'),
(15,8115,0,0,0,2,0,29397,1,0,0,0,'','Duro: Aldor crystal'),
(15,8115,0,0,1,9,0,10338,0,0,0,0,'','Duro: active Scryer quest'),
(15,8115,0,0,1,2,0,29397,1,0,0,0,'','Duro: Scryer crystal'),
(15,8116,0,0,0,9,0,10323,0,0,0,0,'','Ara: active Aldor quest'),
(15,8116,0,0,0,2,0,29411,1,0,0,0,'','Ara: Aldor crystal'),
(15,8116,0,0,1,9,0,10365,0,0,0,0,'','Ara: active Scryer quest'),
(15,8116,0,0,1,2,0,29411,1,0,0,0,'','Ara: Scryer crystal');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
SELECT terminal.`Entry`, message.`GroupID`, 0, '', 16, 0, 100, message.`BroadcastID`, 'Manaforge shutdown'
FROM (SELECT 20209 AS `Entry` UNION ALL SELECT 20417 UNION ALL SELECT 20418 UNION ALL SELECT 20440) AS terminal
CROSS JOIN (SELECT 0 AS `GroupID`, 18155 AS `BroadcastID` UNION ALL SELECT 1,17883 UNION ALL SELECT 2,17884
            UNION ALL SELECT 3,17885 UNION ALL SELECT 4,17900 UNION ALL SELECT 5,17886) AS message;

COMMIT;
