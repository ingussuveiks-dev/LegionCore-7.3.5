-- Thel'zan's Wintergarde Mausoleum encounter starts on the real quest acceptance.
START TRANSACTION;

UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_dragonblight_yorik'
WHERE `entry`=27857 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_dragonblight_thelzan'
WHERE `entry`=27383 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|768
WHERE `entry`=27383 AND `ScriptName`='npc_dragonblight_thelzan';

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,49734,0,0,31,0,3,27851,0,0,0,'','Mausoleum beams target the existing spell dummies'),
(13,3,49735,0,0,31,0,3,27713,0,0,0,'','Terrifying Countenance targets 7th Legion Elite'),
(13,3,49735,0,1,31,0,3,27857,0,0,0,'','Terrifying Countenance targets Yorik'),
(13,3,49735,0,2,31,0,3,26780,0,0,0,'','Terrifying Countenance targets 7th Legion Clerics'),
(13,3,49735,0,3,31,0,4,0,0,0,0,'','Terrifying Countenance targets players');

INSERT IGNORE INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(27383,0,0,'',14,100,27157,'Thelzan appears'),
(27383,1,0,'',14,100,27159,'Thelzan'),
(27383,2,0,'',14,100,27160,'Thelzan'),
(27383,3,0,'',14,100,27161,'Thelzan'),
(27383,4,0,'',14,100,27162,'Thelzan'),
(27383,5,0,'',14,100,27163,'Thelzan addresses Bolvar'),
(27383,6,0,'',14,100,27176,'Thelzan threatens Bolvar'),
(27383,7,0,'',14,100,27164,'Thelzan commands his minions'),
(27857,0,0,'',12,100,27155,'Yorik opens the ritual'),
(27857,1,0,'',12,100,27156,'Yorik raises the phylactery'),
(27857,2,0,'',12,100,27158,'Yorik addresses the legion'),
(27858,0,0,'',14,100,27173,'Bolvar'),
(27858,1,0,'',14,100,27174,'Bolvar'),
(27858,2,0,'',12,100,27175,'Bolvar'),
(27858,3,0,'',12,100,27182,'Bolvar joins the battle'),
(27858,4,0,'',14,100,27180,'Bolvar victory'),
(27858,5,0,'',12,100,27181,'Bolvar farewell');

COMMIT;
