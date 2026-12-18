-- Restore Aggra's actual second and third weapon quests and native choice 274.
START TRANSACTION;

UPDATE quest_template AS quest
JOIN quest_template_locale AS english ON english.ID = quest.ID AND english.locale = 'enUS'
SET quest.LogTitle = english.LogTitle, quest.LogDescription = english.LogDescription,
    quest.QuestDescription = english.QuestDescription, quest.AreaDescription = english.AreaDescription,
    quest.QuestCompletionLog = english.QuestCompletionLog
WHERE quest.ID IN (44406, 43945, 44006) AND quest.LogTitle IS NULL;

UPDATE quest_template_addon SET AllowableClasses = 64
WHERE ID IN (44406, 43945, 44006) AND AllowableClasses = 0;

INSERT INTO creature_template (entry, minlevel, maxlevel, faction, npcflag, unit_flags, unit_flags2,
    flags_extra, WorldEffects, PassiveSpells, ScriptName)
SELECT credit.Entry, 1, 1, template.faction, 0, template.unit_flags, template.unit_flags2,
    template.flags_extra, '', '', ''
FROM creature_template_wdb AS credit
JOIN creature_template AS template ON template.entry = 22515
LEFT JOIN creature_template AS existing ON existing.entry = credit.Entry
WHERE credit.Entry IN (111990, 113791) AND existing.entry IS NULL;

UPDATE quest_objectives SET Amount = 1
WHERE (QuestID, ID, ObjectID) IN ((43945, 286026, 111990), (44006, 286600, 113791)) AND Amount = 0;

UPDATE creature_template SET AIName = 'SmartAI'
WHERE entry = 99531 AND gossip_menu_id = 20186 AND AIName = '' AND ScriptName = '';

INSERT IGNORE INTO smart_scripts (entryorguid, source_type, id, link, event_type, event_chance,
    event_param1, event_param2, action_type, action_param1, action_param2, target_type, comment)
VALUES (99531, 0, 0, 0, 62, 100, 20186, 0, 85, 223033, 2, 7, 'Aggra - Open the additional Shaman artifact choice');

-- An existing weapon quest reward is proof of acquisition. Count each of the
-- three rewards independently, since any specialization can have been first.
INSERT IGNORE INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
WITH routes AS (
    SELECT 0 AS slot, 40224 AS acquisition
    UNION ALL SELECT 1, 39771
    UNION ALL SELECT 2, 40341
), offers AS (
    SELECT 44406 AS quest, 1 AS required
    UNION ALL SELECT 43945, 1
    UNION ALL SELECT 44006, 2
)
SELECT 19, 0, offer.quest, 0, selected.slot + 1, 8, 0, route.acquisition, 0, 0,
    IF(offer.required = 1, selected.slot <> route.slot, selected.slot = route.slot), 0, '',
    'Aggra artifact offers - exact number of previously acquired weapons'
FROM offers AS offer CROSS JOIN routes AS selected CROSS JOIN routes AS route
UNION ALL
SELECT 19, 0, offer.quest, 0, selected.slot + 1, 22, 0, 1469, 0, 0, 0, 0, '',
    'Aggra artifact offers - Maelstrom class hall'
FROM offers AS offer CROSS JOIN routes AS selected
UNION ALL
SELECT 19, 0, offer.quest, 0, selected.slot + 1, 8, 0, 40225, 0, 0, 0, 0, '',
    'Aggra artifact offers - A Ring Reforged rewarded'
FROM offers AS offer CROSS JOIN routes AS selected
UNION ALL
SELECT 19, 0, 44006, 0, route.slot + 1, 14, 0, route.acquisition, 0, 0, 0, 0, '',
    'Your Fullest Potential - the remaining acquisition is still available'
FROM routes AS route;

-- The old class-only row would form an OR branch around the acquisition gates.
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0
    AND SourceEntry = 44006 AND SourceId = 0 AND ElseGroup = 0 AND ConditionTypeOrReference = 15
    AND ConditionTarget = 0 AND ConditionValue1 = 64 AND NegativeCondition = 0;

INSERT IGNORE INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
WITH stages AS (
    SELECT 0 AS stage, 43945 AS quest
    UNION ALL SELECT 1, 44006
), sources AS (
    SELECT 15 AS type, 20186 AS sourceGroup, 0 AS sourceEntry
    UNION ALL SELECT 22, 1, 99531
    UNION ALL SELECT 32, 0, 274
), requirements AS (
    SELECT 22 AS type, 1469 AS value, 'in the class hall' AS rule
    UNION ALL SELECT 15, 64, 'Shaman class'
    UNION ALL SELECT 36, 0, 'living player'
)
SELECT src.type, src.sourceGroup, src.sourceEntry, 0, stage.stage, 9, 0, stage.quest, 0, 0, 0, 0, '',
    'Aggra weapon choice - accepted selection quest'
FROM sources AS src CROSS JOIN stages AS stage
UNION ALL
SELECT src.type, src.sourceGroup, src.sourceEntry, 0, stage.stage, req.type, 0, req.value, 0, 0, 0, 0, '',
    CONCAT('Aggra weapon choice - ', req.rule)
FROM sources AS src CROSS JOIN stages AS stage CROSS JOIN requirements AS req;

INSERT IGNORE INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
VALUES
    (33, 0, 601, 0, 0, 14, 0, 40224, 0, 0, 0, 0, '', 'Aggra choice - Doomhammer route still available'),
    (33, 0, 602, 0, 0, 14, 0, 39771, 0, 0, 0, 0, '', 'Aggra choice - Fist of Ra-den route still available'),
    (33, 0, 603, 0, 0, 14, 0, 40341, 0, 0, 0, 0, '', 'Aggra choice - Sharas''dal route still available');

COMMIT;
