-- The original choice starts a private Voice of Nespirah, even though the same Duarn serves both factions.
INSERT IGNORE INTO `quest_objectives`
(`ID`,`QuestID`,`Type`,`StorageIndex`,`ObjectID`,`Amount`,`Flags`,`Flags2`,`TaskStep`,`Description`,`VerifiedBuild`) VALUES
(9025916,25916,3,0,41531,1,0,0,0,'Speak with Earthmender Duarn',0),
(9025990,25990,3,0,41531,1,0,0,0,'Speak with Earthmender Duarn',0);

INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(11525,1,0,'Let''s speak with Nespirah.',41530,0,0,0,0,NULL,0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,11525,1,0,0,9,0,25916,0,0,0,0,'','Duarn offers the Alliance Breaking Through ritual to a participant'),
(15,11525,1,0,0,41,0,25916,41531,1,1,0,'','The Alliance participant has not heard the final reply'),
(15,11525,1,0,1,9,0,25990,0,0,0,0,'','Duarn offers the Horde Breaking Through ritual to a participant'),
(15,11525,1,0,1,41,0,25990,41531,1,1,0,'','The Horde participant has not heard the final reply');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(41633,0,0,'',14,0,100,0,0,0,41531,'The Voice awakens'),
(41633,1,0,'',12,0,100,0,0,0,41532,'The Voice asks whether it can be heard'),
(41633,2,0,'',12,0,100,0,0,0,41533,'The Voice senses the listeners'),
(41633,3,0,'',12,0,100,0,0,0,41534,'The Voice describes the naga influence'),
(41633,4,0,'',12,0,100,0,0,0,41535,'The Voice describes the naga plans'),
(41633,5,0,'',14,0,100,0,0,0,41536,'The Voice asks for help');

-- The original native summon targets a fixed point. Place it in front of chamber Duarn.
INSERT IGNORE INTO `spell_target_position` (`ID`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(77621,0,-6595.10,4271.55,-562.728,4.2);
