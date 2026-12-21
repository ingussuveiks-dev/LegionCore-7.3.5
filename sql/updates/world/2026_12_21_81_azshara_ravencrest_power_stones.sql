UPDATE `creature_template` SET `ScriptName`='npc_azshara_ravencrest_sister'
WHERE `entry` IN(35880,35881) AND `AIName`='SmartAI' AND `ScriptName`='';

-- Each stone, rather than its sister, channels her Empowered spell.
UPDATE `creature_template_addon` SET `auras`='15507 46933'
WHERE `entry`=35880 AND `auras`='15507 46933 68255';
UPDATE `creature_template_addon` SET `auras`='68268'
WHERE `entry`=35881 AND `auras`='68266 68268';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(68259,'spell_azshara_disrupt_ravencrest_stone'),(68262,'spell_azshara_disrupt_ravencrest_stone');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (13,2,68259,0,0,31,0,3,35880,0,0,0,'','Silisthra stone: target Lady Silisthra'),
    (13,2,68262,0,0,31,0,3,35881,0,0,0,'','Vesthra stone: target Lady Vesthra'),
    (18,35892,68259,0,0,9,0,14295,0,0,0,0,'','Silisthra stone: active Sisters of the Sea'),
    (18,35968,68262,0,0,9,0,14295,0,0,0,0,'','Vesthra stone: active Sisters of the Sea');

INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
VALUES
    (35880,1,0,'',16,0,100,0,0,0,36101,'Lady Silisthra - power dissipates'),
    (35881,1,0,'',16,0,100,0,0,0,36101,'Lady Vesthra - power dissipates');
