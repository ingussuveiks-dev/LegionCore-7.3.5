UPDATE `quest_template`
SET `LogTitle`='Ship Shape',
    `LogDescription`=CASE `ID`
        WHEN 39055 THEN 'Speak with Yanas to start building a transport. Collect the ship once construction is complete.'
        ELSE 'Speak with Solog to start building a transport. Collect the ship once construction is complete.' END,
    `QuestDescription`='Order construction of the first transport, then collect it from the dry dock when it is ready.'
WHERE `ID` IN (39055,39242);

UPDATE `quest_objectives` SET `Description`='Start construction on a Transport ship' WHERE `ID` IN (278938,279096);
UPDATE `quest_objectives` SET `Description`='Interact with the Transport ship once construction is complete' WHERE `ID` IN (278862,279097);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (95002,39055),(94429,39242);

-- Preserve the existing Horde option 18567/5 and use the same broadcast text and ShipmentCrafter service for Yanas.
UPDATE `creature_template` SET `gossip_menu_id`=18567 WHERE `entry`=94429 AND `gossip_menu_id`=0;
INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`)
SELECT 18486,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`
FROM `gossip_menu_option` WHERE `MenuID`=18567 AND `OptionID`=5;

UPDATE `garrison_shipment` SET `questReq`=39055 WHERE `SiteID`=2 AND `ContainerID`=109 AND `NpcEntry`=95002 AND `ShipmentID`=222;
INSERT IGNORE INTO `garrison_shipment` (`SiteID`,`ContainerID`,`NpcEntry`,`questReq`,`classReq`,`ShipmentID`,`comment`)
VALUES (71,109,94429,39242,0,222,'Horde first transport tutorial');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(19,0,39055,0,0,22,0,1473,0,0,0,0,'','Ship Shape Alliance offer belongs at Lunarfall Shipyard'),
(20,0,39055,0,0,22,0,1473,0,0,0,0,'','Ship Shape Alliance reward marker belongs at Lunarfall Shipyard'),
(19,0,39242,0,0,22,0,1474,0,0,0,0,'','Ship Shape Horde offer belongs at Frostwall Shipyard'),
(20,0,39242,0,0,22,0,1474,0,0,0,0,'','Ship Shape Horde reward marker belongs at Frostwall Shipyard');
