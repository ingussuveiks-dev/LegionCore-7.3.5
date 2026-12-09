-- The original shared path starts at the arena floor (native height 130.603).
START TRANSACTION;

UPDATE `waypoints` SET `position_z`=130.6
WHERE `entry`=79483 AND `pointid`=1 AND ABS(`position_z`-2130.6)<0.01;

-- Preserve the five original SmartAI sequences while preventing concurrent starts.
UPDATE `creature_template` SET `ScriptName`='npc_wod_ring_of_trials_guzrug'
WHERE `entry`=79189 AND `AIName`='SmartAI' AND `ScriptName`='';

COMMIT;
