UPDATE `creature_template` SET `ScriptName`='npc_arboretum_catch_hatchling'
WHERE `entry` IN (58384,58385,58386);

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
 ((110557,'spell_arboretum_start_catch'),(110559,'spell_arboretum_catch_impact'),(110576,'spell_arboretum_catch_impact'),
  (110562,'aura_arboretum_catch_juggler'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
 (110557,'spell_arboretum_start_catch'),(110559,'spell_arboretum_catch_impact'),(110576,'spell_arboretum_catch_impact'),
 (110562,'aura_arboretum_catch_juggler');
