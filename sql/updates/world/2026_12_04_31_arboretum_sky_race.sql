-- Native rider summons use a flying serpent vehicle with an actual driver seat.
UPDATE `creature_template` SET `VehicleId`=1999 WHERE `entry` BETWEEN 58521 AND 58525 AND `VehicleId`=0;
INSERT IGNORE INTO `creature_template_movement` (`CreatureId`,`Ground`,`Flight`)
VALUES (58521,1,2),(58522,1,2),(58523,1,2),(58524,1,2),(58525,1,2);
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_race_starter' WHERE `entry`=58529 AND `ScriptName`='';

-- Accept the daily first, then use Windblade's original start option.
INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`VerifiedBuild`)
VALUES (58420,1,0,'I am ready to start the Sky Race.',67212,26972);

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
    `ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,30152,0,0,8,0,30142,0,0,0,0,'','The Sky Race requires the cloud serpent hatching'),
    (19,0,30152,0,0,8,0,30187,0,0,0,0,'','The Sky Race requires the checkpoint lesson'),
    (19,0,30152,0,0,5,0,1271,192,0,0,0,'','The Sky Race requires at least Revered'),
    (15,58420,1,0,0,9,0,30152,0,0,0,0,'','Start only an active incomplete Sky Race');
