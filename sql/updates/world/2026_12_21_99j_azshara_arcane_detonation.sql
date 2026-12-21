DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((68612, 'spell_azshara_detonation_targeting'),
  (68606, 'spell_azshara_detonation_missile'),
  (68601, 'spell_azshara_detonation_summon'),
  (68602, 'spell_azshara_detonation_blast'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
  (68612, 'spell_azshara_detonation_targeting'),
  (68606, 'spell_azshara_detonation_missile'),
  (68601, 'spell_azshara_detonation_summon'),
  (68602, 'spell_azshara_detonation_blast');
UPDATE `creature_template` SET `ScriptName`='npc_azshara_detonation_orb' WHERE `entry`=36295 AND `ScriptName`='';
