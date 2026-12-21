-- Each guest displays one of the original request auras. Only its corresponding
-- player action satisfies that request, then the guest recovers in phase 6.
UPDATE creature_template SET npcflag = npcflag | 1
WHERE entry = 35186 AND AIName = 'SmartAI';

UPDATE smart_scripts
SET event_phase_mask = 1 << id,
    link = 20 + id,
    comment = 'Kezan Partygoer - Matching skill - Credit the entertainer'
WHERE entryorguid IN (35175, 35186) AND source_type = 0 AND id BETWEEN 0 AND 4
  AND event_type = 8 AND event_param1 = 66909 + id AND action_type = 33 AND action_param1 = 35175;

UPDATE smart_scripts
SET event_phase_mask = 32, link = 8, comment = 'Kezan Partygoer - After recovery - Remove Happy Partygoer'
WHERE entryorguid IN (35175, 35186) AND source_type = 0 AND id = 5
  AND event_type = 1 AND action_type = 28 AND action_param1 = 66916;

UPDATE smart_scripts
SET link = 7, action_param2 = 2, comment = 'Kezan Partygoer - Matched request - Become happy'
WHERE entryorguid IN (35175, 35186) AND source_type = 0 AND id = 6
  AND event_type = 61 AND action_type = 11 AND action_param1 = 66916;

INSERT IGNORE INTO smart_scripts
    (entryorguid, source_type, id, link, event_type, event_phase_mask, event_chance,
     event_param1, event_param2, event_param3, event_param4,
     action_type, action_param1, action_param2, target_type, comment)
WITH requests AS (
    SELECT 0 AS choice, 66909 AS player_spell, 75042 AS guest_aura
    UNION ALL SELECT 1, 66910, 75044
    UNION ALL SELECT 2, 66911, 75046
    UNION ALL SELECT 3, 66912, 75048
    UNION ALL SELECT 4, 66913, 75050
)
SELECT guest.entry, 0, rule.id, rule.link, rule.event_type, rule.phase_mask, 100,
       rule.event_1, rule.event_2, rule.event_3, rule.event_4,
       rule.action_type, rule.action_1, rule.action_2, rule.target_type, rule.comment
FROM creature_template guest
CROSS JOIN (
    SELECT 7 AS id, 0 AS link, 61 AS event_type, 0 AS phase_mask,
           0 AS event_1, 0 AS event_2, 0 AS event_3, 0 AS event_4,
           22 AS action_type, 6 AS action_1, 0 AS action_2, 1 AS target_type,
           'Kezan Partygoer - Start recovery' AS comment
    UNION ALL SELECT 8, 0, 61, 0, 0, 0, 0, 0, 31, 1, 5, 1, 'Kezan Partygoer - Pick a new request'
    UNION ALL SELECT 9, 0, 25, 0, 0, 0, 0, 0, 22, 6, 0, 1, 'Kezan Partygoer - Keep recovery across an AI reset'
    UNION ALL SELECT 10 + choice, 0, 1, 1 << choice, 100, 100, 1000, 1000,
                     11, guest_aura, 34, 1, 'Kezan Partygoer - Display the current request aura'
              FROM requests
    UNION ALL SELECT 15 + choice, 0, 64, 1 << choice, 0, 0, 0, 0,
                     1, choice, 0, 7, 'Kezan Partygoer - Tell the visitor the current request'
              FROM requests
    UNION ALL SELECT 20 + choice, 25 + choice, 61, 0, 0, 0, 0, 0,
                     28, guest_aura, 0, 1, 'Kezan Partygoer - Clear the satisfied request aura'
              FROM requests
    UNION ALL SELECT 25 + choice, 6, 61, 0, 0, 0, 0, 0,
                     1, 5 + choice, 0, 7, 'Kezan Partygoer - Thank the entertainer'
              FROM requests
    UNION ALL SELECT 30 + choice, IF(choice = 4, 8, 31 + choice), IF(choice = 0, 25, 61), 0, 0, 0, 0, 0,
                     28, guest_aura, 0, 1, 'Kezan Partygoer - Clear stale requests on AI reset'
              FROM requests
    UNION ALL SELECT 40 + 5 * request.choice + answer.choice, 0, 8, 1 << request.choice,
                     answer.player_spell, 0, 1500, 1500,
                     1, request.choice, 0, 7, 'Kezan Partygoer - Remind the entertainer after a different skill'
              FROM requests request
              JOIN requests answer ON request.choice <> answer.choice
) rule
WHERE guest.entry IN (35175, 35186) AND guest.AIName = 'SmartAI';

-- A reactive event belongs to the actual visiting player. The existing
-- no-happy condition is kept and mirrored in both quest alternatives.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
SELECT 22, script.id + 1, script.entryorguid, 0, branch.else_group,
       predicate.condition_type, predicate.target_index,
       CASE predicate.check_kind
           WHEN 0 THEN branch.quest
           WHEN 1 THEN 66908
           WHEN 2 THEN 66916
           ELSE CASE script.event_phase_mask WHEN 1 THEN 75042 WHEN 2 THEN 75044 WHEN 4 THEN 75046 WHEN 8 THEN 75048 WHEN 16 THEN 75050 END
       END,
       0, 0, predicate.check_kind = 2, predicate.comment
FROM smart_scripts script
CROSS JOIN (SELECT 0 AS else_group, 14113 AS quest UNION ALL SELECT 1, 14153) branch
CROSS JOIN (
    SELECT 0 AS check_kind, 9 AS condition_type, 0 AS target_index, 'Kezan Partygoer requires an unfinished party quest' AS comment
    UNION ALL SELECT 1, 1, 0, 'Kezan Partygoer requires the native ensemble'
    UNION ALL SELECT 2, 1, 1, 'Kezan Partygoer is ready for a new interaction'
    UNION ALL SELECT 3, 1, 1, 'Kezan Partygoer displays this request'
) predicate
WHERE script.entryorguid IN (35175, 35186) AND script.source_type = 0 AND script.event_phase_mask IN (1, 2, 4, 8, 16)
  AND ((script.event_type = 8 AND (script.id BETWEEN 0 AND 4 OR script.id BETWEEN 40 AND 64))
       OR (script.event_type = 64 AND script.id BETWEEN 15 AND 19));

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
SELECT 22, reset.event_group, guest.entry, 0, 0, 1, 1, 66916, 0, 0, reset.negated, 'Kezan Partygoer preserves the happy recovery state'
FROM creature_template guest
CROSS JOIN (SELECT 10 AS event_group, 0 AS negated UNION ALL SELECT 31, 1) reset
WHERE guest.entry IN (35175, 35186) AND guest.AIName = 'SmartAI';

-- Use the 7.3.5 broadcast records for localized requests and replies.
INSERT IGNORE INTO creature_text
    (CreatureID, GroupID, ID, Text, Type, Language, Probability, BroadcastTextID, comment)
SELECT guest.entry, line.group_id, line.text_id, '', 12, 0, 100, line.broadcast_id, 'Kezan Partygoer'
FROM creature_template guest
CROSS JOIN (
    SELECT 0 AS group_id, 0 AS text_id, 40222 AS broadcast_id
    UNION ALL SELECT 1, 0, 40223
    UNION ALL SELECT 2, 0, 40224
    UNION ALL SELECT 3, 0, 40225
    UNION ALL SELECT 4, 0, 40226
    UNION ALL SELECT 5, 0, 35417
    UNION ALL SELECT 5, 1, 35418
    UNION ALL SELECT 5, 2, 35419
    UNION ALL SELECT 5, 3, 35420
    UNION ALL SELECT 6, 0, 35421
    UNION ALL SELECT 6, 1, 35422
    UNION ALL SELECT 6, 2, 35423
    UNION ALL SELECT 6, 3, 35424
    UNION ALL SELECT 7, 0, 35425
    UNION ALL SELECT 7, 1, 35426
    UNION ALL SELECT 7, 2, 35427
    UNION ALL SELECT 7, 3, 35428
    UNION ALL SELECT 8, 0, 35429
    UNION ALL SELECT 8, 1, 35430
    UNION ALL SELECT 8, 2, 35431
    UNION ALL SELECT 8, 3, 35432
    UNION ALL SELECT 9, 0, 35433
    UNION ALL SELECT 9, 1, 35434
    UNION ALL SELECT 9, 2, 35435
    UNION ALL SELECT 9, 3, 35436
) line
WHERE guest.entry IN (35175, 35186) AND guest.AIName = 'SmartAI';
