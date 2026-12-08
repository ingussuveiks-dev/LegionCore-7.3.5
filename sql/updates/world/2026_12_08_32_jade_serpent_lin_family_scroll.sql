START TRANSACTION;

UPDATE gameobject_template
SET ScriptName = 'go_jade_serpent_lin_family_scroll'
WHERE entry = 221413 AND type = 2 AND ScriptName = '';

UPDATE creature_template
SET ScriptName = 'npc_jade_serpent_lin_da_gu'
WHERE entry = 72726 AND AIName = '' AND ScriptName = '';

INSERT IGNORE INTO spell_script_names (spell_id, ScriptName)
VALUES (145884, 'spell_jade_serpent_lin_terrace_missiles'),
       (146918, 'spell_jade_serpent_lin_terrace_missiles');

INSERT IGNORE INTO areatrigger_scripts (entry, ScriptName)
SELECT customEntry, 'at_jade_serpent_lin_terrace_field'
FROM areatrigger_template
WHERE (entry, spellId, customEntry) IN ((1276, 147143, 5237), (1277, 147152, 5240));

-- Native area triggers require an admission action before they invoke the AI.
-- Moment 1 enters the field, action 15 leaves aura ownership with the AI, and flags 10 admit hostile players.
INSERT IGNORE INTO areatrigger_actions (entry, customEntry, id, moment, actionType, targetFlags, spellId, comment)
SELECT entry, customEntry, 0, 1, 15, 10, CASE entry WHEN 1276 THEN 145883 ELSE 146919 END,
       'Lin Da-Gu - admit hostile players'
FROM areatrigger_template
WHERE (entry, spellId, customEntry) IN ((1276, 147143, 5237), (1277, 147152, 5240));

COMMIT;