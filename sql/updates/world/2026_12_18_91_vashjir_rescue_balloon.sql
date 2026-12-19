-- Keep the two authored arrival credit rows and give their matching quest attempts the surface presentation.
UPDATE `areatrigger_scripts` SET `ScriptName`='at_vashjir_rescue_balloon'
WHERE `entry` IN(5984,5985) AND `ScriptName`='SmartTrigger';

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_rescue_balloon'
WHERE `entry`=42627 AND `AIName`='' AND `ScriptName`='';

-- The elevated spell targets are separate from the balloon floating next to each chest.
UPDATE `creature` SET `modelid`=0 WHERE `guid`=201928 AND `id`=41572 AND `modelid`=32786;

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`MinTimer`,`MaxTimer`,`SpellID`,`comment`) VALUES
(40645,0,0,'',12,0,100,0,0,0,42257,0,0,0,'Jorlan Trueblade - Alliance rescue arrival'),
(40921,0,0,'',12,0,100,0,0,0,42258,0,0,0,'Blood Guard Toldrek - Horde rescue arrival');
