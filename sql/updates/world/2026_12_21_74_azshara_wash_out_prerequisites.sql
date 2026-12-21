UPDATE quest_template_addon SET PrevQuestID = 0 WHERE ID = 14345 AND PrevQuestID = 14133;
UPDATE quest_template_addon SET NextQuestID = 0 WHERE ID = 14133 AND NextQuestID = 14345;

INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget,
 ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES
(19, 0, 14345, 0, 0, 8, 0, 14131, 0, 0, 0, 0, '', 'Wash Out requires A Little Pick-me-up rewarded'),
(19, 0, 14345, 0, 0, 8, 0, 14132, 0, 0, 0, 0, '', 'Wash Out requires That''s Just Rude! rewarded'),
(19, 0, 14345, 0, 0, 8, 0, 14324, 0, 0, 0, 0, '', 'Wash Out requires Full of Hot Water rewarded'),
(19, 0, 14345, 0, 1, 8, 0, 14133, 0, 0, 0, 0, '', 'Wash Out accepts a saved reward from the retired route');


