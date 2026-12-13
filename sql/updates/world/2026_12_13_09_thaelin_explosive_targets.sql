-- The Alliance bomb has its own proximity conditions on the shared timed action lists.
UPDATE `smart_scripts`
SET `action_param1`=CASE `id` WHEN 0 THEN 7588002 WHEN 2 THEN 7588000 END
WHERE `entryorguid`=75881 AND `source_type`=0 AND `event_type`=60 AND `action_type`=80
  AND ((`id`=0 AND `action_param1`=7588000) OR (`id`=2 AND `action_param1`=7588002));
