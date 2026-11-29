-- Use the native flame and fizzle spells on the original Trial of Fire runes.
START TRANSACTION;

UPDATE `creature_template`
SET `AIName`='', `ScriptName`='npc_azshara_trial_of_fire'
WHERE `entry`=34774 AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(66222,'spell_azshara_trial_fire_fizzle'),
(66212,'spell_azshara_trial_fire_dancing');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(13,3,66190,32,16,'Trial of Fire: Flame Strike targets players'),
(13,1,71233,32,16,'Trial of Fire: Flame Strike marker targets players');

COMMIT;
