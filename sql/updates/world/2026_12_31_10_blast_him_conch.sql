START TRANSACTION;

-- Both Slithering Cove assignments must be rewarded before the boss offer.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 19, 0, 27606, 0, 0, 8, 0, q.ID, 'Blast Him! requires both Slithering Cove assignments'
FROM quest_template q WHERE q.ID IN (27584, 27586)
  AND NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceEntry = 27606
    AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 8 AND c.ConditionTarget = 0 AND c.ConditionValue1 = q.ID);

-- The native spell already requires focus 1689. The original event dispatch starts the shared encounter.
INSERT INTO event_scripts (id, delay, command, datalong, datalong2, dataint, x, y, z, o)
SELECT 26466, 0, 10, 46009, 180000, 0, -3608.64, -6238.02, 1.17154, 1.99376
WHERE NOT EXISTS (SELECT 1 FROM event_scripts s WHERE s.id = 26466 AND s.command = 10 AND s.datalong = 46009);

DELETE FROM creature
WHERE guid = 250639 AND id = 46009 AND map = 0 AND zoneId = 4922 AND areaId = 5479
  AND EXISTS (SELECT 1 FROM event_scripts s WHERE s.id = 26466 AND s.command = 10 AND s.datalong = 46009);

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, NegativeCondition, Comment)
SELECT 17, 0, 85784, 0, 0, p.predicate, 0, p.value, p.radius, p.negated, 'Heth''Jatari Conch admission'
FROM (
    SELECT 6 AS predicate, 67 AS value, 0 AS radius, 0 AS negated
    UNION ALL SELECT 23, 5479, 0, 0
    UNION ALL SELECT 9, 27606, 0, 0
    UNION ALL SELECT 29, 46009, 120, 1
) p
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 17 AND c.SourceEntry = 85784
    AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = p.predicate AND c.ConditionTarget = 0
    AND c.ConditionValue1 = p.value AND c.ConditionValue2 = p.radius AND c.NegativeCondition = p.negated);

COMMIT;
