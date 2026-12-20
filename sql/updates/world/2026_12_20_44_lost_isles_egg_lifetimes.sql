-- SmartAI passes the Biggest Egg lifetime to SummonGameObject in seconds.
UPDATE smart_scripts SET action_param2 = 30
WHERE entryorguid = 38224 AND source_type = 0 AND id = 1 AND link = 0
  AND event_type = 6 AND event_phase_mask = 0 AND event_chance = 100 AND event_flags = 0
  AND event_param1 = 0 AND event_param2 = 0 AND event_param3 = 0 AND event_param4 = 0
  AND action_type = 50 AND action_param1 = 201977 AND action_param2 = 30000
  AND action_param3 = 0 AND action_param4 = 0 AND action_param5 = 0 AND action_param6 = 0
  AND target_type = 1 AND target_param1 = 0 AND target_param2 = 0 AND target_param3 = 0
  AND target_x = 0 AND target_y = 0 AND target_z = 0 AND target_o = 0;
