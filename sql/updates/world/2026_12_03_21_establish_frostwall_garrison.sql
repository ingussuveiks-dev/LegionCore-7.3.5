-- Enable First Time in Garrison after the native Master Surveyor credit, while the quest awaits turn-in.
UPDATE `spell_area`
SET `quest_end` = 0, `quest_end_status` = 0
WHERE `spell` = 175536 AND `area` = 6720 AND `autocast` = 0
  AND `quest_start` = 34378 AND `quest_start_status` = 2
  AND `quest_end` = 34378 AND `quest_end_status` = 64;

-- Legion 26972: 168116 activates scene 833, the named Horde Garrison construction package.
INSERT INTO `spell_scene` (`SceneScriptPackageID`, `MiscValue`, `PlaybackFlags`, `CustomDuration`, `ScriptName`, `comment`)
SELECT 984, 833, 20, 0, NULL, 'Establish Your Garrison - Garrison Construction'
WHERE NOT EXISTS (SELECT 1 FROM `spell_scene` WHERE `MiscValue` = 833);
