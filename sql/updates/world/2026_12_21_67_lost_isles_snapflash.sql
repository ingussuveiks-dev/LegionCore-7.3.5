-- Keep the stock item selector, camera relay, capture and flash spells.
INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(68280, 'spell_lost_isles_snapflash'), (68281, 'aura_lost_isles_snapflash');

-- Area reevaluation should only reveal cameras whose objective is still missing.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,70661,0,0,41,0,14031,37872,1,1,0,'','Snapflash - show cave painting 1 until captured'),
(17,0,70678,0,0,41,0,14031,37895,1,1,0,'','Snapflash - show cave painting 2 until captured'),
(17,0,70680,0,0,41,0,14031,37896,1,1,0,'','Snapflash - show cave painting 3 until captured'),
(17,0,70681,0,0,41,0,14031,37897,1,1,0,'','Snapflash - show the pygmy altar until captured');
