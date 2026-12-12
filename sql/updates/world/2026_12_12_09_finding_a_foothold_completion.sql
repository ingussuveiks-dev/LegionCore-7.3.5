-- Waypoint 3 already records objective 79697 in action 2.
-- Follow it with the native 34582 completion spell and keep the exploration/event flag it requires.
UPDATE `smart_scripts`
SET `action_type`=85, `action_param1`=178783, `comment`='Prophet Velen - Waypoint 3 - Cast the native Foothold completion'
WHERE `entryorguid`=79635 AND `source_type`=0 AND `id`=3 AND `link`=0
  AND `event_type`=40 AND `event_param1`=3 AND `event_param2`=79635
  AND `action_type`=15 AND `action_param1`=34582 AND `target_type`=23;
