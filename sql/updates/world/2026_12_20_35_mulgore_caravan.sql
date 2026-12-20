-- Ahmo's introduction can be skipped. Keep RewardNextQuest for the dialogue handoff.
UPDATE quest_template_addon SET NextQuestID = 0 WHERE ID = 24459 AND NextQuestID = 749;
UPDATE quest_template_addon SET PrevQuestID = 0 WHERE ID = 749 AND PrevQuestID = 24459;

-- Preserve the breadcrumb route for players who accepted it and hide it once Morin's work has begun.
INSERT INTO conditions
  (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget,
   ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES
  (19, 0, 24459, 0, 0, 14, 0, 749, 0, 0, 0, 'Morin Cloudstalker - only before The Ravaged Caravan'),
  (19, 0, 749, 0, 0, 14, 0, 24459, 0, 0, 0, 'The Ravaged Caravan - direct offer'),
  (19, 0, 749, 0, 1, 8, 0, 24459, 0, 0, 0, 'The Ravaged Caravan - after the accepted introduction')
ON DUPLICATE KEY UPDATE Comment = conditions.Comment;
