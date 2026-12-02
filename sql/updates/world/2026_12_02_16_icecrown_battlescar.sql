-- Use the authored Battlescar Signal Fire event and native kill objective.
START TRANSACTION;

INSERT IGNORE INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`) VALUES
(20069,5,10,30924,180000,0,7229.436,3642.27,809.0175,0);

UPDATE `creature_template` SET `faction`=2116,`AIName`='SmartAI',`ScriptName`='npc_icecrown_battlescar_iskalder'
WHERE `entry`=30924 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_icecrown_battlescar_vardmadra'
WHERE `entry`=30945 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template_addon` SET `auras`='58102' WHERE `entry`=30924 AND IFNULL(`auras`,'')='';

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,25715,0,0,31,0,3,30924,0,0,0,'','The movement target starts at Iskalder'),
(13,1,25727,0,0,31,0,3,30959,0,0,0,'','Nightswood arrives at the movement target'),
(13,1,25745,0,0,31,0,3,30945,0,0,0,'','Battlescar Possession targets Vardmadra');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`Emote`,`Sound`,`BroadcastTextID`,`comment`) VALUES
(30924,0,0,'',14,100,0,1167,31540,'Possessed Iskalder'),
(30945,0,0,'',14,100,457,13824,31528,'Vardmadra arrives'),
(30945,1,0,'',14,100,457,13825,31530,'Vardmadra witnesses Iskalder fall'),
(30945,2,0,'',14,100,457,13824,31531,'Vardmadra and Iskalder'),
(30945,3,0,'',14,100,0,1168,31533,'Vardmadra resists Nightswood'),
(30945,4,0,'',14,100,457,1167,31534,'Vardmadra possessed'),
(30955,0,0,'',14,100,457,13824,31532,'Lady Nightswood');

COMMIT;
