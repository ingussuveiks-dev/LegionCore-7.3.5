-- The forward post report must come from the original faction's injured lookout.
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_injured_lookout'
WHERE `entry` IN(41562,41779) AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(41562,0,0,'',12,0,100,0,0,0,41483,'Alliance lookout reports the attack on the forward post'),
(41779,0,0,'',12,0,100,0,0,0,42256,'Horde lookout reports the attack on the forward post');
