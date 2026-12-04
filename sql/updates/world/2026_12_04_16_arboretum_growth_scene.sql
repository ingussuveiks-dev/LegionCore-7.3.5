-- The original choice opens the owned Windblade scene. The native terminal receipt advances the quest.
DELETE FROM `smart_scripts`
WHERE `entryorguid` = 58420 AND `source_type` = 0 AND
    ((`id` = 0 AND `event_type` = 62 AND `event_param1` = 58420 AND `action_type` = 33 AND `action_param1` = 58572) OR
     (`id` = 1 AND `event_type` = 61 AND `action_type` = 72));

UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_arboretum_windblade'
WHERE `entry` = 58420 AND `AIName` = 'SmartAI' AND `ScriptName` = '';
UPDATE `creature_template` SET `ScriptName` = 'npc_arboretum_growth_instructor'
WHERE `entry` = 58572 AND `AIName` = '' AND `ScriptName` = '';

INSERT INTO `spell_scene` (`SceneScriptPackageID`, `MiscValue`, `PlaybackFlags`, `CustomDuration`, `ScriptName`, `comment`)
VALUES (218, 218, 0, 0, 'scene_arboretum_serpent_growth', 'They Grow Like Weeds')
ON DUPLICATE KEY UPDATE `ScriptName` = 'scene_arboretum_serpent_growth';
