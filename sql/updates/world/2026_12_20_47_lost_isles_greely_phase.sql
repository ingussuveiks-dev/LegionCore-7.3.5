-- Keep mine visibility and the first-summon pulse until the cart objective is complete.
UPDATE spell_area SET quest_end_status = 41
WHERE area = 4720 AND spell IN (73568,73607) AND quest_start = 25110 AND quest_start_status = 64
  AND quest_end = 25184 AND quest_end_status = 66 AND aura_spell = 0 AND autocast = 1;

-- Preserve the summoned actor's existing SmartAI in the owner-bound delegate.
UPDATE creature_template
SET AIName = '', ScriptName = 'npc_lost_isles_mine_assistant'
WHERE entry = 39199 AND AIName = 'SmartAI' AND ScriptName = '';
