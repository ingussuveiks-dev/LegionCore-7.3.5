-- The engineers offer the three rescue preparations after the faction's Desperate Plan handoff.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,25894,0,0,8,0,25893,0,0,0,0,'','Hostile Waters requires the Alliance Desperate Plan handoff'),
(19,0,25895,0,0,8,0,25893,0,0,0,0,'','Come Prepared requires the Alliance Desperate Plan handoff'),
(19,0,25897,0,0,8,0,25893,0,0,0,0,'','Unfurling Plan requires the Alliance Desperate Plan handoff'),
(19,0,25969,0,0,8,0,25968,0,0,0,0,'','Hostile Waters requires the Horde Desperate Plan handoff'),
(19,0,25970,0,0,8,0,25968,0,0,0,0,'','Come Prepared requires the Horde Desperate Plan handoff'),
(19,0,25971,0,0,8,0,25968,0,0,0,0,'','Unfurling Plan requires the Horde Desperate Plan handoff'),
(19,0,25898,0,0,8,0,25894,0,0,0,0,'','Alliance rescue requires Hostile Waters'),
(19,0,25898,0,0,8,0,25895,0,0,0,0,'','Alliance rescue requires Come Prepared'),
(19,0,25898,0,0,8,0,25897,0,0,0,0,'','Alliance rescue requires Unfurling Plan'),
(19,0,25972,0,0,8,0,25969,0,0,0,0,'','Horde rescue requires Hostile Waters'),
(19,0,25972,0,0,8,0,25970,0,0,0,0,'','Horde rescue requires Come Prepared'),
(19,0,25972,0,0,8,0,25971,0,0,0,0,'','Horde rescue requires Unfurling Plan');
