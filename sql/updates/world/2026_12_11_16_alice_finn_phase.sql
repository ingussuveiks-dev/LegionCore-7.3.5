-- Alice accepts A Parting Favor before offering A Piece of the Puzzle.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (23,6722,10,0,2,28,0,35339,0,0,0,0,'','Alice Finn is ready to turn in A Parting Favor'),
       (23,6722,10,0,2,8,0,35353,0,0,1,0,'','A Piece of the Puzzle has not been rewarded'),
       (23,6722,10,0,2,8,0,35380,0,0,1,0,'','Alice Finn has not finished her final conversation'),
       (23,6722,10,0,3,8,0,35339,0,0,0,0,'','A Parting Favor has been rewarded'),
       (23,6722,10,0,3,8,0,35353,0,0,1,0,'','A Piece of the Puzzle has not been rewarded'),
       (23,6722,10,0,3,8,0,35380,0,0,1,0,'','Alice Finn has not finished her final conversation');
