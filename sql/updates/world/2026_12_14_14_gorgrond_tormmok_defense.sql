-- Keep the original expedition-site spawn and remove the coincident duplicate.
DELETE FROM `creature` WHERE `guid` = 302367 AND `id` = 83820 AND `map` = 1116
  AND ABS(`position_x` - 4854.46) < 0.01 AND ABS(`position_y` - 1392.67) < 0.01;

UPDATE `creature_template` SET `ScriptName` = 'npc_gorgrond_tormmok', `gossip_menu_id` = 16793
WHERE `entry` = 83820 AND `AIName` = '' AND `ScriptName` = '';

INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (83820, 36037);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,36037,0,0,1,0,167837,0,0,0,0,'','Tormmok offers recruitment after his defense and conversation');

INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (16792,24416);
INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(16792,0,0,'I doubt he took that well...',85355,0,0,0,0,NULL,0,19342);

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`MinTimer`,`MaxTimer`,`SpellID`,`comment`) VALUES
(83820,0,0,'',14,0,100,0,0,0,85316,0,0,0,'Tormmok - first wave'),
(83820,1,0,'',14,0,100,0,0,0,85313,0,0,0,'Tormmok - second wave'),
(83820,2,0,'',14,0,100,0,0,0,85314,0,0,0,'Tormmok - last wave'),
(83820,4,0,'',12,0,100,0,0,0,85351,0,0,0,'Tormmok - defenders won'),
(83820,5,0,'',12,0,100,0,0,0,85307,0,0,0,'Tormmok - death');
