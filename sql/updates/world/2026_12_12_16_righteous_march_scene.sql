-- The original client scene drives the siege. Its landing event orders the existing teleport.
UPDATE `spell_scene`
SET `ScriptName` = 'scene_righteous_march_flight'
WHERE `MiscValue` = 720 AND `SceneScriptPackageID` = 898;

DELETE FROM `spell_script_names`
WHERE `spell_id` = 149625 AND `ScriptName` IN ('RighteousMarch::flight_spell', 'RighteousMarch::flight_aura');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(149625, 'RighteousMarch::flight_spell'),
(149625, 'RighteousMarch::flight_aura');

DELETE FROM `smart_scripts`
WHERE `entryorguid` = 7514500 AND `source_type` = 9 AND `id` = 1
  AND `action_type` = 33 AND `action_param1` = 72458;

DELETE FROM `spell_linked_spell`
WHERE `spell_trigger` = -149625 AND `spell_effect` = 165484 AND `type` = 0;
