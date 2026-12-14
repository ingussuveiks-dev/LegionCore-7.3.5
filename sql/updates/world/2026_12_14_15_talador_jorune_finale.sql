-- The original return mages were captured at the Garden of K'ure in WoD.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(146980558,78741,1116,6662,7032,1,1,'4191',2532.17,2726.31,235.037,0,180),
(146980559,78740,1116,6662,7032,1,1,'4192',2532.25,2726.89,235.037,0,180);

UPDATE `creature_template` SET `ScriptName`='npc_talador_jorune_mage'
WHERE `entry` IN (78513,78515,78740,78741) AND `ScriptName`='';
UPDATE `creature_template` SET `gossip_menu_id`=16367 WHERE `entry`=78740 AND `gossip_menu_id`=0;

UPDATE `quest_template_addon` SET `PrevQuestID`=34414 WHERE `ID`=34447 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=34415 WHERE `ID`=34448 AND `PrevQuestID`=0;

INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(16356,0,0,'I am ready to confront Kaelynara.',81134,0,0,0,0,NULL,0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16356,0,0,0,9,0,34447,0,0,0,0,'','Manduil offers the mine departure during Kaelynara Sunchaser'),
(15,16357,0,0,0,9,0,34448,0,0,0,0,'','Elandra offers the mine departure during Kaelynara Sunchaser'),
(15,16367,0,0,0,28,0,34447,0,0,0,0,'','The Horde return option requires defeating Kaelynara'),
(15,16367,0,0,1,28,0,34448,0,0,0,0,'','The Alliance return option requires defeating Kaelynara');

-- Entry is acknowledged after the original teleport reaches the actual garden.
DELETE FROM `smart_scripts` WHERE `entryorguid`=78513 AND `source_type`=0 AND `id`=0
  AND `event_type`=62 AND `event_param1`=16357 AND `action_type`=33 AND `action_param1`=78703;
