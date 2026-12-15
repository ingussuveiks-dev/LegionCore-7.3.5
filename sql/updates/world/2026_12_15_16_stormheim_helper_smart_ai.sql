-- The registered Stormheim script derives from SmartAI and the factory still selects it first.
-- Declare that capability for the shared helper so its native SmartAI despawn can run.
UPDATE `creature_template`
SET `AIName` = 'SmartAI'
WHERE `entry` = 35845 AND `AIName` = '' AND `ScriptName` = 'npc_stormheim_might_actor';
