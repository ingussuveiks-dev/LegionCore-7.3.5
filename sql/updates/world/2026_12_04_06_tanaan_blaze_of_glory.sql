-- Enable the original holdout and trail scenes only while their quest needs them.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0,
    `quest_start_status` = CASE WHEN `spell` = 164611 THEN 8 ELSE `quest_start_status` END
WHERE `spell` IN (164609, 164611) AND `area` = 7041 AND `autocast` = 1
 AND `quest_start` = 34422 AND `quest_end` = 34422 AND `quest_start_status` = 10 AND `quest_end_status` = 64;

-- Two of the original path 10568 huts lie in the adjoining subzone.
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`)
SELECT `spell`, 7038, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `autocast`, `quest_start_status`, `quest_end_status`
FROM `spell_area` WHERE `spell` = 164611 AND `area` = 7041 AND `quest_start` = 34422 AND `quest_end` = 0
 AND NOT EXISTS (SELECT 1 FROM `spell_area` AS `western` WHERE `western`.`spell` = 164611 AND `western`.`area` = 7038);

UPDATE `spell_scene`
SET `ScriptName` = 'scene_blaze_of_glory'
WHERE (`MiscValue` = 770 AND `SceneScriptPackageID` = 933 OR `MiscValue` = 771 AND `SceneScriptPackageID` = 934)
 AND COALESCE(`ScriptName`, '') = '';

UPDATE `spell_scene_event` SET `Event` = 'Push'
WHERE `MiscValue` = 770 AND `Event` = '' AND `trigerSpell` = 165072 AND `MonsterCredit` = 0;

DELETE FROM `spell_scene_event`
WHERE `MiscValue` = 771 AND `Event` = '' AND `trigerSpell` = 165991 AND `MonsterCredit` = 81760;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 165988, 'spell_blaze_of_glory_inferno'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = 165988 AND `ScriptName` = 'spell_blaze_of_glory_inferno');
