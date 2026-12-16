-- Bind the placed teapot and the existing Stay a While scene package.
START TRANSACTION;

UPDATE `gameobject_template`
SET `ScriptName` = 'go_jade_forest_cho_teapot'
WHERE `entry` = 212900 AND `type` = 22 AND `Data0` = 123246 AND `ScriptName` = '';

INSERT INTO `spell_scene` (`SceneScriptPackageID`, `MiscValue`, `PlaybackFlags`, `CustomDuration`, `ScriptName`)
VALUES (147, 106, 1, 0, 'scene_jade_forest_cho_tea')
ON DUPLICATE KEY UPDATE `MiscValue` = `spell_scene`.`MiscValue`;

COMMIT;
