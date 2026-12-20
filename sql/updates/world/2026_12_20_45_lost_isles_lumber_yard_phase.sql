-- Keep Phase 09 available from the completed mine cart objective until the Victory reward.
UPDATE spell_area SET quest_end_status = 43
WHERE spell = 73756 AND area = 4720 AND autocast = 1 AND aura_spell = 0
  AND quest_start = 25184 AND quest_start_status = 66 AND quest_end = 25265 AND quest_end_status = 74;
