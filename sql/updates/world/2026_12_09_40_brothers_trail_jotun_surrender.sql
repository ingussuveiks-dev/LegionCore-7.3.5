-- Preserve the original 40% surrender, dialogue, spell credit and Spark.
UPDATE creature_template
SET ScriptName = 'npc_brothers_trail_jotun'
WHERE entry = 107361 AND AIName = 'SmartAI' AND ScriptName = '';
