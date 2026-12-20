-- The original replacement work starts at the same faction foreman after the first destroyer battle.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (93822,39655),(94789,39674);
UPDATE `quest_template_addon` SET `PrevQuestID`=39401 WHERE `ID`=39674 AND `PrevQuestID`=0;

INSERT IGNORE INTO `garrison_shipment` (`SiteID`,`ContainerID`,`NpcEntry`,`questReq`,`classReq`,`ShipmentID`,`comment`) VALUES
(2,119,95002,39655,0,232,'Lunarfall replacement destroyer tutorial'),
(71,121,94429,39674,0,234,'Frostwall replacement destroyer tutorial');

INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(18486,7,28,'I would like to build another destroyer.',0,0,0,0,0,'',0,0),
(18567,7,28,'I would like to build another destroyer.',0,0,0,0,0,'',0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(15,18486,7,0,0,9,0,39655,0,0,0,'Yanas offers the replacement during If At First You Fail, Try Again!'),
(15,18567,7,0,0,9,0,39674,0,0,0,'Solog offers the replacement during If At First You Fail, Try Again!');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(191191,'spell_draenor_collect_replacement_destroyer');

-- Restore the default display from the original English locale already stored for both quests.
UPDATE `quest_template` AS `quest`
JOIN `quest_template_locale` AS `english` ON `english`.`ID`=`quest`.`ID` AND `english`.`locale`='enUS'
SET `quest`.`LogTitle`=COALESCE(`quest`.`LogTitle`,`english`.`LogTitle`),
    `quest`.`LogDescription`=COALESCE(`quest`.`LogDescription`,`english`.`LogDescription`),
    `quest`.`QuestDescription`=COALESCE(`quest`.`QuestDescription`,`english`.`QuestDescription`),
    `quest`.`PortraitGiverText`=COALESCE(`quest`.`PortraitGiverText`,`english`.`PortraitGiverText`),
    `quest`.`PortraitGiverName`=COALESCE(`quest`.`PortraitGiverName`,`english`.`PortraitGiverName`)
WHERE `quest`.`ID` IN (39655,39674) AND `english`.`LogTitle`<>'';

UPDATE `quest_objectives` AS `objective`
JOIN `quest_objectives_locale` AS `english` ON `english`.`ID`=`objective`.`ID` AND `english`.`locale`='enUS'
SET `objective`.`Description`=`english`.`Description`
WHERE `objective`.`ID` IN (279793,279794,279821,279822) AND `objective`.`Description` IS NULL AND `english`.`Description`<>'';

INSERT IGNORE INTO `quest_offer_reward_locale` (`ID`,`Locale`,`OfferRewardText`,`VerifiedBuild`)
SELECT `ID`,'ruRU',`RewardText`,`VerifiedBuild` FROM `quest_offer_reward`
WHERE `ID` IN (39655,39674)
    AND HEX(`RewardText`)='D09ED182D0BBD0B8D187D0BDD0B0D18F20D180D0B0D0B1D0BED182D0B02C20D0BAD0BED0BCD0B0D0BDD0B4D0B8D18021';

UPDATE `quest_offer_reward` AS `reward`
JOIN `quest_offer_reward_locale` AS `english` ON `english`.`ID`=`reward`.`ID` AND `english`.`Locale`='enUS'
SET `reward`.`RewardText`=`english`.`OfferRewardText`
WHERE `reward`.`ID` IN (39655,39674) AND `english`.`OfferRewardText`<>''
    AND HEX(`reward`.`RewardText`)='D09ED182D0BBD0B8D187D0BDD0B0D18F20D180D0B0D0B1D0BED182D0B02C20D0BAD0BED0BCD0B0D0BDD0B4D0B8D18021';
