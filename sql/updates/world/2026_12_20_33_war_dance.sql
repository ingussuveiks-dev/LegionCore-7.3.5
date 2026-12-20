-- Retain Orno's SmartAI combat while restoring his Stonetalon Pass encounter.
UPDATE creature_template
SET ScriptName = 'npc_mulgore_orno_war_dance'
WHERE entry = 36931 AND AIName = 'SmartAI' AND ScriptName = '';
