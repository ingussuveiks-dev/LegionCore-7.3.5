-- The Traitor's True Name (34792). Keep each authored transition from restarting every update.
UPDATE `smart_scripts` SET `action_param2`=75
WHERE `entryorguid`=80076 AND `source_type`=0 AND `id`=2 AND `event_type`=11 AND `action_type`=42 AND `action_param2`=1;
UPDATE `smart_scripts` SET `event_flags`=`event_flags` | 1, `event_param2`=40, `action_param2`=2
WHERE `entryorguid`=80076 AND `source_type`=0 AND `id`=3 AND `event_type`=2 AND `action_type`=80 AND `action_param1`=8007602;

-- Othaar speaks at 75% and 60%. Hold the current threshold while he speaks.
INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_flags`,`event_param1`,`event_param2`,
     `action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
    (80076,0,6,0,2,1,0,75,80,8007603,2,1,'Exarch Othaar - 75% health - first confession'),
    (80076,0,7,0,2,1,0,60,80,8007604,2,1,'Exarch Othaar - 60% health - brief Demonic Bulwark'),
    (8007603,9,0,0,0,0,0,0,1,5,0,1,'Exarch Othaar - confess the betrayal of Velen'),
    (8007603,9,1,0,0,0,2500,2500,42,0,60,1,'Exarch Othaar - allow damage down to 60%'),
    (8007604,9,0,0,0,0,0,0,11,166650,2,1,'Exarch Othaar - cast Demonic Bulwark'),
    (8007604,9,1,0,0,0,0,0,1,6,0,1,'Exarch Othaar - serve the Legion'),
    (8007604,9,2,0,0,0,2500,2500,1,7,0,1,'Exarch Othaar - warn of Sargeras'),
    (8007604,9,3,0,0,0,2500,2500,28,166650,0,1,'Exarch Othaar - end Demonic Bulwark'),
    (8007604,9,4,0,0,0,0,0,42,0,40,1,'Exarch Othaar - allow damage down to the native transformation'),
    (80076,0,8,0,25,0,0,0,80,8007605,2,1,'Exarch Othaar - replace the previous combat list on reset'),
    (80076,0,9,0,7,0,0,0,78,0,0,1,'Exarch Othaar - reset the once-only events when evading'),
    (8007605,9,0,0,0,0,0,0,42,0,75,1,'Exarch Othaar - restore the first health threshold'),
    (8007605,9,1,0,0,0,0,0,103,0,0,1,'Exarch Othaar - clear the transformation root'),
    (8007605,9,2,0,0,0,0,0,28,166650,0,1,'Exarch Othaar - clear Demonic Bulwark'),
    (8007605,9,3,0,0,0,0,0,28,74878,0,1,'Exarch Othaar - clear transformation growth'),
    (8007605,9,4,0,0,0,0,0,28,178500,0,1,'Exarch Othaar - clear the transformation cosmetic'),
    (82625,0,9,0,25,0,0,0,80,8262501,2,1,'Socrethar - cancel the previous retreat list on reset'),
    (82625,0,10,0,7,0,0,0,78,0,0,1,'Socrethar - reset the once-only events when evading'),
    (8262501,9,0,0,0,0,0,0,42,0,60,1,'Socrethar - restore the retreat threshold'),
    (8262501,9,1,0,0,0,0,0,103,0,0,1,'Socrethar - clear the retreat root'),
    (8262501,9,2,0,0,0,0,0,28,166650,0,1,'Socrethar - clear Demonic Bulwark'),
    (8262501,9,3,0,0,0,0,0,8,2,0,1,'Socrethar - restore aggression');

UPDATE `smart_scripts` SET `action_param2`=60
WHERE `entryorguid`=82625 AND `source_type`=0 AND `id`=1 AND `event_type`=11 AND `action_type`=42 AND `action_param2`=1;
UPDATE `smart_scripts` SET `event_flags`=`event_flags` | 1, `event_param2`=60, `action_param2`=2
WHERE `entryorguid`=82625 AND `source_type`=0 AND `id`=2 AND `event_type`=2 AND `action_type`=80 AND `action_param1`=8262500;

-- The successful Demonic Rift spell hit already dispatches the native defense credit.
DELETE FROM `smart_scripts`
WHERE `action_type`=33 AND `action_param1`=82605
  AND ((`entryorguid`=82625 AND `source_type`=0 AND `id`=7 AND `event_type`=2)
    OR (`entryorguid`=8262500 AND `source_type`=9 AND `id`=0));
