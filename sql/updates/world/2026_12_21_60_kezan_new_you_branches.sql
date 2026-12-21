-- Align the bank and shopping branches with Candy Cane and Chip Endale.
-- Bank NextQuestID already gives each shopping quest its intended prerequisite.
-- An alternate rewarded bank branch remains valid after a character appearance change.
UPDATE conditions
SET ConditionValue1 = CASE SourceEntry WHEN 14109 THEN 0 WHEN 14110 THEN 1 END
WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0 AND SourceId = 0 AND ElseGroup = 0
  AND ConditionTypeOrReference = 20 AND ConditionTarget = 0 AND NegativeCondition = 0
  AND ((SourceEntry = 14109 AND ConditionValue1 = 1) OR (SourceEntry = 14110 AND ConditionValue1 = 0));

UPDATE quest_template_addon
SET PrevQuestID = 26711, NextQuestID = 14113
WHERE ID = 14109 AND PrevQuestID = 24520 AND NextQuestID = 14153;

UPDATE quest_template_addon
SET NextQuestID = 14153
WHERE ID = 14110 AND PrevQuestID = 26712 AND NextQuestID = 14113;

-- Each corrected shopping NextQuestID supplies the intended Party prerequisite.
-- Keep the other shopping reward as a recovery path for saved characters from the crossed branches.
UPDATE quest_template_addon
SET PrevQuestID = CASE ID WHEN 14113 THEN 14110 WHEN 14153 THEN 14109 END
WHERE NextQuestID = 14115
  AND ((ID = 14113 AND PrevQuestID = 14109) OR (ID = 14153 AND PrevQuestID = 14110));

-- The bank, wardrobe and party are each one story step with two gender variants.
UPDATE quest_template_addon
SET ExclusiveGroup = CASE
    WHEN ID IN (26711, 26712) THEN 26711
    WHEN ID IN (14109, 14110) THEN 14109
    WHEN ID IN (14113, 14153) THEN 14113
END
WHERE ID IN (26711, 26712, 14109, 14110, 14113, 14153) AND ExclusiveGroup = 0;
