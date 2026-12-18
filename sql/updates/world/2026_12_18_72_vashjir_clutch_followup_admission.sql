-- The original Clutch follow-up offers open after Erunak rewards Wake of Destruction.
-- Source 19 preserves the reward path for quests accepted by older characters.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,25884,0,0,8,0,25887,0,0,0,0,'','Come Hell or High Water requires rewarded Wake of Destruction'),
(19,0,25885,0,0,8,0,25887,0,0,0,0,'','Alliance What? What? In My Gut requires rewarded Wake of Destruction'),
(19,0,25888,0,0,8,0,25887,0,0,0,0,'','Alliance Decompression requires rewarded Wake of Destruction'),
(19,0,26008,0,0,8,0,25887,0,0,0,0,'','Horde Decompression requires rewarded Wake of Destruction'),
(19,0,26040,0,0,8,0,25887,0,0,0,0,'','Horde What? What? In My Gut requires rewarded Wake of Destruction');
