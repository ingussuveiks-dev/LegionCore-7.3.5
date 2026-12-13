-- Skytalon Meshaal's quest flight uses broadcast 86449 and the named taxi spell 169588.
UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=84498 AND `gossip_menu_id`=16875 AND `AIName`='' AND `ScriptName`='';

INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`)
VALUES (16875,0,0,'Fly me to Talon Watch.',86449);

INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES (84498,0,0,0,'',62,0,100,0,16875,0,85,169588,7,'Skytalon Meshaal - Quest flight option selected - Cast Veil Terokk to Talon Watch');

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16875,0,0,0,28,0,34998,0,0,0,0,'','Skytalon Meshaal: show quest flight while Talon Watch is ready for turn-in'),
(22,1,84498,0,0,28,0,34998,0,0,0,0,'','Skytalon Meshaal: start quest flight while Talon Watch is ready for turn-in');
