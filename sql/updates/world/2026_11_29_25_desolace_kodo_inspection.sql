-- Restore the original Smeed variants using the matching Legion BroadcastText IDs.
INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(11596,0,0,'',12,0,100,0,0,0,7301,'Smeed Scrabblescrew - Kodo inspection'),
(11596,0,1,'',12,0,100,0,0,0,7302,'Smeed Scrabblescrew - Kodo inspection'),
(11596,0,2,'',12,0,100,0,0,0,7303,'Smeed Scrabblescrew - Kodo inspection');
