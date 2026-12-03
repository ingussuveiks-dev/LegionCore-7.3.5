-- Keep the authored ride scene for the active quest. Its early native credit is deferred by the spell script.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 158228 AND `area` = 6720 AND `autocast` = 1 AND `quest_start` = 34402
  AND `quest_start_status` = 10 AND `quest_end` = 34402 AND `quest_end_status` = 64;

UPDATE `spell_scene`
SET `ScriptName` = 'scene_durotan_ride'
WHERE `MiscValue` = 594 AND `SceneScriptPackageID` = 778 AND COALESCE(`ScriptName`, '') = '';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 158228, 'spell_frostfire_durotan_ride'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = 158228 AND `ScriptName` = 'spell_frostfire_durotan_ride');
