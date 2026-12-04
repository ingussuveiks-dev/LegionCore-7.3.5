-- Credit follows the actual hatchling. The original guide, dialogue, and three egg models are retained.
DELETE FROM `smart_scripts`
WHERE `entryorguid` = 58228 AND `source_type` = 0 AND `id` = 0 AND `event_type` = 19
    AND `event_param1` = 30142 AND `action_type` = 33 AND `action_param1` = 58315;

UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_arboretum_skythorn'
WHERE `entry` = 58228 AND `AIName` = 'SmartAI' AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_arboretum_hatching_view'
WHERE `entry` = 58315 AND `AIName` = '' AND `ScriptName` = '';
