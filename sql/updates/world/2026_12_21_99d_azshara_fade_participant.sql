-- The original Katrana death and Kalecgos finisher keep their SmartAI sequence.
UPDATE `creature_template` SET `ScriptName` = 'npc_azshara_fade_katrana'
WHERE `entry` = 36638 AND `AIName` = 'SmartAI' AND `ScriptName` IN ('', 'npc_azshara_fade_katrana');

UPDATE `creature_template` SET `ScriptName` = 'npc_azshara_fade_malicion'
WHERE `entry` = 36649 AND `AIName` = 'SmartAI' AND `ScriptName` IN ('', 'npc_azshara_fade_malicion');

-- Preserve the Kalecgos cleanup callback when the old proximity credit is absent.
UPDATE `smart_scripts` SET `event_type` = 6
WHERE `entryorguid` = 36649 AND `source_type` = 0 AND `id` = 4 AND `event_type` = 61
  AND `action_type` = 45 AND `action_param1` = 2 AND `action_param2` = 1 AND `target_type` = 11 AND `target_param1` = 36689;

DELETE FROM `smart_scripts`
WHERE `entryorguid` = 36649 AND `source_type` = 0 AND `id` = 3 AND `event_type` = 6 AND `link` = 4
  AND `action_type` = 33 AND `action_param1` = 36649 AND `target_type` = 18 AND `target_param1` = 30;
