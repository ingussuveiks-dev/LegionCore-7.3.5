-- The spawn event has no action invoker. Cast Socrethar's own protection on himself.
UPDATE `smart_scripts` SET `target_type`=1
WHERE `entryorguid`=20132 AND `source_type`=0 AND `id`=0 AND `link`=0
  AND `event_type`=11 AND `event_phase_mask`=0 AND `event_chance`=100 AND `event_flags`=0
  AND `action_type`=11 AND `action_param1`=37539 AND `action_param2`=0
  AND `target_type`=0;
