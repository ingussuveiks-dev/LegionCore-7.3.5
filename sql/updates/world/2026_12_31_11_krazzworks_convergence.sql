START TRANSACTION;

-- Infestation (28588) remains in the addon. Both other Krazzworks assignments must also be rewarded.
-- The original Highbank addon already links both 28593 and 28594 as possible predecessor routes.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 19, 0, p.quest, 0, 0, 8, 0, p.required, 'Krazzworks convergence requires all assigned quests'
FROM (
    SELECT 28589 AS quest, 28584 AS required
    UNION ALL SELECT 28589, 28586
    UNION ALL SELECT 28595, 28592
    UNION ALL SELECT 28595, 28593
    UNION ALL SELECT 28595, 28594
) p
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceEntry = p.quest
    AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 8 AND c.ConditionTarget = 0 AND c.ConditionValue1 = p.required);

UPDATE quest_template_addon SET PrevQuestID = 28589 WHERE ID = 28590 AND PrevQuestID = 0;
UPDATE quest_template SET RewardNextQuest = 28590 WHERE ID = 28589 AND RewardNextQuest = 0;

COMMIT;
