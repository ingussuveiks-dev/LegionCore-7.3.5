-- Resurrection on the placed Alora now grants her own objective.
-- Keep the Executioner's native kill credit, Soul Absorb and combat text.
DELETE FROM `smart_scripts`
WHERE `entryorguid` = 105641 AND `source_type` = 0 AND `id` = 1 AND `link` = 0
  AND `event_type` = 6 AND `action_type` = 33 AND `action_param1` = 105649 AND `target_type` = 7;
