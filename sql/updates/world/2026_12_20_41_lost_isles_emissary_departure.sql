-- Keep Sassy's Bladefist Bay departure available after Thrall hands over the Sealed Package.
-- Source 22 groups use the SmartAI event ID plus one: 38387, event 9.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference, ConditionTarget,
     ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES
    (15, 11146, 1, 0, 0, 28, 0, 25266, 0, 0, 0, 'Lost Isles departure requires the active completed Warchief''s Emissary delivery'),
    (15, 11146, 1, 0, 0, 2, 0, 52582, 1, 0, 0, 'Lost Isles departure requires the carried Sealed Package'),
    (22, 10, 38387, 0, 0, 8, 0, 25265, 0, 0, 0, 'Sassy departure requires the Victory reward'),
    (22, 10, 38387, 0, 0, 28, 0, 25266, 0, 0, 0, 'Sassy departure requires the active completed Warchief''s Emissary delivery'),
    (22, 10, 38387, 0, 0, 2, 0, 52582, 1, 0, 0, 'Sassy departure requires the carried Sealed Package');
