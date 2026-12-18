-- Restore Sea Legs for the underwater artifact search and keep access from the original zone quests.
-- Status masks 74 = complete/incomplete/rewarded, 43 = none/complete/incomplete/failed, 64 = rewarded.
INSERT INTO spell_area (spell, area, quest_start, quest_end, aura_spell, racemask, classmask, active_event,
    gender, autocast, quest_start_status, quest_end_status)
SELECT 73701, area.Id, branch.questStart, branch.questEnd, 0, 0, branch.classMask, 0,
    2, 1, branch.startStatus, branch.endStatus
FROM (SELECT 4815 AS Id UNION ALL SELECT 5144 UNION ALL SELECT 5145) AS area
CROSS JOIN (
    SELECT 24432 AS questStart, 0 AS questEnd, 0 AS classMask, 64 AS startStatus, 0 AS endStatus
    UNION ALL SELECT 25929, 0, 0, 64, 0
    UNION ALL SELECT 43644, 40341, 64, 74, 43
) AS branch
JOIN quest_template AS quest ON quest.ID = branch.questStart
WHERE (branch.questStart <> 43644 OR area.Id IN (5144, 5145))
    AND NOT EXISTS (SELECT 1 FROM spell_area AS existing WHERE existing.spell = 73701 AND existing.area = area.Id
       AND existing.quest_start = branch.questStart AND existing.aura_spell = 0 AND existing.racemask = 0
       AND existing.classmask = branch.classMask AND existing.active_event = 0 AND existing.gender = 2);
