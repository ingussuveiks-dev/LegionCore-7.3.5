-- The sealed chest is quest loot for all four Bounty variants. The opened chest belongs to the accepted Key.
UPDATE quest_template SET ItemDrop1 = 58205, ItemDropQuantity1 = 1
WHERE ID IN (26399, 26412, 26782, 26783) AND ItemDrop1 = 0 AND ItemDropQuantity1 = 0;
UPDATE quest_template SET ItemDrop1 = 58490, ItemDropQuantity1 = 1
WHERE ID = 26400 AND ItemDrop1 = 0 AND ItemDropQuantity1 = 0;

-- Keep the existing combat cadence. The actual death covers an attempt that ends before the first periodic cast.
DELETE FROM smart_scripts WHERE entryorguid = 4260 AND source_type = 0 AND id = 1;
INSERT INTO smart_scripts
    (entryorguid, source_type, id, event_type, event_chance, action_type, action_param1, action_param3, target_type, comment)
VALUES
    (4260, 0, 1, 6, 100, 86, 80277, 7, 1, 'Venture Co. Shredder - On actual death - Open the eligible attacker Bounty');

DELETE FROM conditions WHERE SourceTypeOrReferenceId = 18 AND SourceGroup = 43003 AND SourceEntry = 80277 AND SourceId = 0;
INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, Comment)
VALUES
    (18, 43003, 80277, 0, 0, 9, 0, 26400, 'Venture Co. Sawblade - Require the active Universal Key quest');
