-- The original fleet foremen offer the next step after Naval Commander.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (93822,39404),(94789,39401);

-- The 60-second tutorial orders use separate containers from the transport and ordinary destroyer orders.
INSERT IGNORE INTO `garrison_shipment` (`SiteID`,`ContainerID`,`NpcEntry`,`questReq`,`classReq`,`ShipmentID`,`comment`) VALUES
(2,114,95002,39404,0,227,'Lunarfall first destroyer tutorial'),
(71,115,94429,39401,0,228,'Frostwall first destroyer tutorial');

INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(18486,6,28,'Start construction on our first destroyer.',0,0,0,0,0,'',0,0),
(18567,6,28,'Start construction on our first destroyer.',0,0,0,0,0,'',0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(15,18486,5,0,0,9,0,39055,0,0,0,'Yanas offers the first transport during Ship Shape'),
(15,18567,5,0,0,9,0,39242,0,0,0,'Solog offers the first transport during Ship Shape'),
(15,18486,6,0,0,9,0,39404,0,0,0,'Yanas offers the first destroyer during Destroying the Competition'),
(15,18567,6,0,0,9,0,39401,0,0,0,'Solog offers the first destroyer during Destroying the Competition');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(185609,'spell_draenor_first_destroyer_blueprint');
