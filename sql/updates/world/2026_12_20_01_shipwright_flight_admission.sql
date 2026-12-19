-- Match the existing gossip option gates at the two native SmartAI flight actions.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(22,4,81103,0,0,28,0,38257,0,0,0,0,'','Dungar: Iron Docks flight while We Need a Shipwright is ready to turn in'),
(22,4,79407,0,0,28,0,38568,0,0,0,0,'','Bron: Iron Docks flight while We Need a Shipwright is ready to turn in');
