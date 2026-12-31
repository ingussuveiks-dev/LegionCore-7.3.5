-- Install Wyneth's caster template once per SmartAI instance, including through resets.
UPDATE `smart_scripts`
SET `event_flags`=257
WHERE `entryorguid`=34846 AND `source_type`=0 AND `id`=2 AND `link`=0
  AND `event_type`=11 AND `event_chance`=100 AND `event_flags`=0
  AND `action_type`=58 AND `action_param1`=1 AND `action_param2`=9532
  AND `action_param3`=6800 AND `action_param4`=10800 AND `action_param5`=30
  AND `action_param6`=15 AND `target_type`=1;
