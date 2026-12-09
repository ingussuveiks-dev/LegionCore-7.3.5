-- Friend of the Exarchs (34788): wire the three original candidates to their native choices.
UPDATE `creature_template`
SET `ScriptName`='npc_exarch_follower_candidate', `gossip_menu_id`=CASE `entry`
    WHEN 82489 THEN 16745 WHEN 82491 THEN 16741 WHEN 82492 THEN 16744 END
WHERE `entry` IN (82489,82491,82492) AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_exarch_follower_naielle'
WHERE `entry`=80079 AND `ScriptName`='';

-- Restore Chel's missing link using his original greeting and confirmation texts.
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (16741,24342);
INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,
     `ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`)
VALUES
    (16741,0,0,'Chel, I choose you!',85039,0,0,0,0,'Are you sure this is the follower you want?',85037,0),
    (16741,1,0,'I want to talk with other applicants.',85038,0,0,0,0,'',0,0);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 15,`MenuID`,`OptionID`,0,0,9,0,34788,0,0,0,0,'','Friend of the Exarchs still needs a selection'
FROM `gossip_menu_option` WHERE `MenuID` IN (16741,16744,16745) AND `OptionID` IN (0,1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 15,`MenuID`,`OptionID`,0,0,23,0,7120,0,0,0,0,'','The Council interviews take place at the Altar of Sha''tar'
FROM `gossip_menu_option` WHERE `MenuID` IN (16741,16744,16745) AND `OptionID` IN (0,1);

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (171662,'spell_exarch_finalize_follower_choice');
