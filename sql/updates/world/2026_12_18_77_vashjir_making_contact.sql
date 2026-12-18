-- Restore the original Nespirah dialogue menu and the talk objective completed at the end of the sequence.
UPDATE `creature_template` SET `gossip_menu_id`=11525,`ScriptName`='npc_vashjir_earthmender_duarn'
WHERE `entry`=41531 AND `gossip_menu_id`=0 AND `ScriptName`='' AND `AIName`='';

INSERT IGNORE INTO `quest_objectives`
(`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,`TaskStep`,`Description`,`VerifiedBuild`) VALUES
(9025900,25900,3,0,41531,1,0,0,0,'Speak with Earthmender Duarn',0);

INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(11525,0,0,'Whenever you''re ready, Duarn.',41467,0,0,0,0,NULL,0,0);

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(41531,0,0,'',14,0,100,0,0,0,41462,'Making Contact first invocation'),
(41531,1,0,'',14,0,100,0,0,0,41463,'Making Contact second invocation'),
(41531,2,0,'',16,0,100,0,0,0,41464,'Making Contact reaction'),
(41531,3,0,'',12,0,100,0,0,0,41465,'Making Contact last reply');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,11525,0,0,0,9,0,25900,0,0,0,0,'','Duarn offers the Making Contact dialogue to an active participant'),
(15,11525,0,0,0,41,0,25900,41531,1,1,0,'','Duarn has not finished this player''s Making Contact dialogue'),
(19,0,25907,0,0,8,0,25900,0,0,0,0,'','Slave Labor follows Making Contact'),
(19,0,25908,0,0,8,0,25900,0,0,0,0,'','Stick it to Them follows Making Contact');
