-- Dungar's authored quest-flight options are on menu 16597.
UPDATE `creature_template` SET `gossip_menu_id` = 16597 WHERE `entry` = 81103 AND `gossip_menu_id` = 0;

-- Enforce the menu's quest-state conditions when the taxi SmartAI actions execute.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,81103,0,0,28,0,34676,0,0,0,0,'','Dungar: Talador flight while The Critical Path is ready to turn in'),
(22,1,81103,0,1,28,0,37183,0,0,0,0,'','Dungar: Talador flight while the campaign variant is ready to turn in'),
(22,3,81103,0,0,28,0,34674,0,0,0,0,'','Dungar: Nagrand flight while Taking the Fight to Nagrand is ready to turn in'),
(22,3,81103,0,1,28,0,37184,0,0,0,0,'','Dungar: Nagrand flight while the campaign variant is ready to turn in');
