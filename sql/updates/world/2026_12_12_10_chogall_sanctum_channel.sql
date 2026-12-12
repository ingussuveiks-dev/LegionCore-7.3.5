-- End Cho'gall's indefinite ritual channel after his second line, before the original sanctum walk.
-- Retain the reset cast and remove the duplicate OOC cast that would restart it during the walk.
UPDATE `smart_scripts`
SET `action_type`=92, `action_param1`=1, `action_param2`=165059, `action_param3`=1, `link`=6,
    `comment`='Cho''gall - Before walking into the sanctum - Interrupt the indefinite ritual channel'
WHERE `entryorguid`=81822 AND `source_type`=0 AND `id`=3 AND `event_type`=61
  AND `link`=0 AND `action_type`=28 AND `action_param1`=165059 AND `target_type`=1;

DELETE FROM `smart_scripts` WHERE `entryorguid`=81822 AND `source_type`=0 AND `id`=6
  AND `event_type`=61 AND `action_type`=28 AND `action_param1`=165059 AND `target_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`target_type`,`comment`) VALUES
(81822,0,6,0,61,0,100,0,0,0,0,0,28,165059,1,'Cho''gall - Before walking into the sanctum - Remove the ritual visual');

UPDATE `smart_scripts` SET `link`=3
WHERE `entryorguid` IN (8182200,8182201) AND `source_type`=9 AND `id`=5
  AND `event_type`=0 AND `link`=0 AND `action_type`=1 AND `action_param1`=1 AND `target_type`=1;

DELETE FROM `smart_scripts` WHERE `entryorguid`=81822 AND `source_type`=0 AND `id`=5
  AND `event_type`=1 AND `event_flags`=1 AND `action_type`=11 AND `action_param1`=165059 AND `target_type`=1;
