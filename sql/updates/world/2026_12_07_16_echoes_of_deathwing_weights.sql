-- Restore the seven progress contributions from the 7.3.5 quest data.
UPDATE quest_objectives AS objective
JOIN (
    SELECT 279812 AS ID, 108014 AS ObjectID, 17 AS OldAmount, 6.0 AS OldWeight, 10 AS Amount, 10.0 AS Weight
    UNION ALL SELECT 279813,  96287,  40, 2.5, 20,  5.0
    UNION ALL SELECT 279814, 108009, 100, 1.0, 40,  2.5
    UNION ALL SELECT 279818,  96588,  15, 7.0,  7, 15.0
    UNION ALL SELECT 280407,  98957,  20, 5.0, 10, 10.0
    UNION ALL SELECT 282758, 104733,  20, 5.0, 10, 10.0
    UNION ALL SELECT 284611,  96021,  12, 9.0,  7, 15.0
) AS original ON original.ID=objective.ID AND original.ObjectID=objective.ObjectID
SET objective.Amount=original.Amount, objective.TaskStep=original.Weight
WHERE objective.QuestID=39576 AND objective.Type=0 AND objective.Flags=92
  AND objective.Amount=original.OldAmount AND objective.TaskStep=original.OldWeight;
