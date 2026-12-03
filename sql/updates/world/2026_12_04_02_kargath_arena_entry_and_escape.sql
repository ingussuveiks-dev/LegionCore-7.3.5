-- Restore the original stages and bind the actual Arena scene events and cave arrival credit.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `area` = 7025 AND `quest_start` = 34429 AND `quest_end` = 34429
 AND ((`spell` = 165271 AND `autocast` = 1 AND `quest_start_status` = 8 AND `quest_end_status` = 66)
   OR (`spell` = 165549 AND `autocast` = 1 AND `quest_start_status` = 10 AND `quest_end_status` = 64)
   OR (`spell` = 166216 AND `autocast` = 0 AND `quest_start_status` = 10 AND `quest_end_status` = 64));

UPDATE `spell_scene`
SET `ScriptName` = 'scene_arena_entry'
WHERE `MiscValue` = 795 AND `SceneScriptPackageID` = 945 AND COALESCE(`ScriptName`, '') = '';

UPDATE `spell_scene_event`
SET `Event` = 'Credit', `trigerSpell` = 0
WHERE `MiscValue` = 795 AND `Event` = '' AND `trigerSpell` = 166216 AND `MonsterCredit` = 82139;

INSERT INTO `spell_scene_event` (`MiscValue`, `Event`, `trigerSpell`, `MonsterCredit`, `comment`)
SELECT 795, 'Phase', 166216, 0, 'Kill Your Hundred - Kargath reveal in the arena'
WHERE NOT EXISTS (SELECT 1 FROM `spell_scene_event` WHERE `MiscValue` = 795 AND `Event` = 'Phase');

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 165265, 'spell_arena_escape_credit'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = 165265 AND `ScriptName` = 'spell_arena_escape_credit');

-- The cave has a single on-enter root. It does not have a Link event 1.
UPDATE `smart_scripts`
SET `link` = 0
WHERE `entryorguid` = 600 AND `source_type` = 13 AND `id` = 0 AND `link` = 1
 AND `event_type` = 89 AND `action_type` = 85 AND `action_param1` = 165265 AND `target_type` = 7
 AND NOT EXISTS (SELECT 1 FROM (SELECT `id` FROM `smart_scripts` WHERE `entryorguid` = 600 AND `source_type` = 13 AND `id` = 1) AS `linked`);
