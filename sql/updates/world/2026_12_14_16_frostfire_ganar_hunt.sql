-- Daggermaw Hunt keeps the existing encounter paths and wave publications.
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_ganar_hunt_start' WHERE `entry`=70909 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_ganar_hunt_controller' WHERE `entry`=231006 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_ganar_hunt_escort' WHERE `entry`=70878 AND `ScriptName`='';

-- The acceptance delegate publishes the controller's formation for its actual quest owner.
DELETE FROM `smart_scripts` WHERE `entryorguid`=70909 AND `source_type`=0 AND `id`=1
  AND `event_type`=19 AND `event_param1`=32791 AND `action_type`=45 AND `target_param1`=231006;

UPDATE `smart_scripts` SET `action_param1`=3 WHERE `source_type`=9 AND `entryorguid`=7087800 AND `id`=2
  AND `action_type`=1 AND `target_param1`=73998 AND `action_param1`=1;
UPDATE `smart_scripts` SET `action_type`=45,`action_param1`=32791,`action_param2`=70909,`target_type`=1
WHERE `source_type`=9 AND `entryorguid`=7087801 AND `id`=6 AND `action_type`=33 AND `action_param1`=70909;

-- Move the original waits onto the summons. The living reinforcement actors give their individual arrival credits.
UPDATE `smart_scripts` SET `event_param1`=20000,`event_param2`=20000
WHERE `source_type`=9 AND `entryorguid`=7087802 AND `id`=2 AND `action_type`=107 AND `action_param1`=1;
UPDATE `smart_scripts` SET `event_param1`=12000,`event_param2`=12000
WHERE `source_type`=9 AND `entryorguid`=7087802 AND `id`=6 AND `action_type`=107 AND `action_param1`=3;
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid`=7087802 AND `action_type`=33
  AND ((`id`=1 AND `action_param1`=71846) OR (`id`=5 AND `action_param1`=71765));
UPDATE `smart_scripts` SET `action_param1`=3 WHERE `source_type`=9 AND `entryorguid`=7087802 AND `id`=3
  AND `action_type`=1 AND `target_param1`=74199 AND `action_param1`=0;
UPDATE `smart_scripts` SET `action_param1`=2000 WHERE `source_type`=9 AND `entryorguid`=7087802 AND `id`=7
  AND `action_type`=41 AND `action_param1`=0;
