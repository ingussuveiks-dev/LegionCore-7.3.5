START TRANSACTION;

-- Legion vehicle action bars read creature_template slots, while the two native spells are already catalogued.
UPDATE creature_template t
JOIN creature_template_spell s ON s.entry = t.entry AND s.spell = 91571
JOIN creature_template_spell d ON d.entry = t.entry AND d.spell = 91574
SET t.spell1 = 91571, t.spell2 = 91574
WHERE t.entry = 49135 AND t.VehicleId = 1376 AND t.spell1 = 0 AND t.spell2 = 0;

-- The two rounds affect the three original Off The Wall targets around Highbank.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, Comment)
SELECT 13, v.effects, v.spell, 0, e.bucket, 31, 0, 3, e.entry, 'Skyshredder rounds target the original Highbank defenses'
FROM (SELECT 1 AS effects, 91571 AS spell UNION ALL SELECT 7, 91574) v
CROSS JOIN (SELECT 0 AS bucket, 49124 AS entry UNION ALL SELECT 1, 49025 UNION ALL SELECT 2, 49060) e
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 13 AND c.SourceEntry = v.spell
    AND c.SourceGroup = v.effects AND c.ElseGroup = e.bucket AND c.ConditionTypeOrReference = 31 AND c.ConditionTarget = 0
    AND c.ConditionValue1 = 3 AND c.ConditionValue2 = e.entry);

COMMIT;
