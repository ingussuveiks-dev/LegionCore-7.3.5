-- Some world databases already contain the native scene without a trigger script.
UPDATE `spell_scene` SET `ScriptName`='scene_frostfire_fury_rescue'
WHERE `MiscValue`=306 AND `SceneScriptPackageID`=605 AND (`ScriptName` IS NULL OR `ScriptName`='');
