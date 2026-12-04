-- Keep one personal copy of Maxwell from native summon 190886. Its five-minute
-- spell duration is the offer timeout; the acceptance speech still ends it early.
START TRANSACTION;

UPDATE creature_template AS giver
JOIN smart_scripts AS speech ON speech.entryorguid = giver.entry AND speech.source_type = 0 AND speech.id = 1
JOIN smart_scripts AS timer ON timer.entryorguid = giver.entry AND timer.source_type = 0 AND timer.id = 4
SET giver.ScriptName = 'npc_dalaran_maxwell_tyrosus', speech.link = 0
WHERE giver.entry = 92909 AND giver.AIName = 'SmartAI' AND giver.ScriptName = ''
  AND speech.event_type = 61 AND speech.action_type = 1 AND speech.action_param1 = 0 AND speech.link = 4
  AND timer.event_type = 61 AND timer.action_type = 41 AND timer.action_param1 = 30000 AND timer.link = 0;

DELETE timer FROM smart_scripts AS timer
JOIN creature_template AS giver ON giver.entry = timer.entryorguid AND giver.ScriptName = 'npc_dalaran_maxwell_tyrosus'
LEFT JOIN smart_scripts AS inbound ON inbound.entryorguid = timer.entryorguid AND inbound.source_type = 0 AND inbound.link = 4
WHERE timer.entryorguid = 92909 AND timer.source_type = 0 AND timer.id = 4 AND inbound.id IS NULL
  AND timer.event_type = 61 AND timer.action_type = 41 AND timer.action_param1 = 30000 AND timer.link = 0;

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 190886, 'spell_dalaran_maxwell_invitation'
WHERE EXISTS (SELECT 1 FROM creature_template WHERE entry = 92909 AND ScriptName = 'npc_dalaran_maxwell_tyrosus')
  AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id = 190886 AND ScriptName = 'spell_dalaran_maxwell_invitation');

COMMIT;
