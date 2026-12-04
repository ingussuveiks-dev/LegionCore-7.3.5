START TRANSACTION;

UPDATE `creature_template` SET `gossip_menu_id`=12090,`npcflag`=`npcflag`|1,`ScriptName`='npc_twilight_citadel_commander'
    WHERE `entry` IN(46076,46117) AND `gossip_menu_id`=0 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_twilight_citadel_escort_leader'
    WHERE `entry` IN(46114,46119) AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_twilight_citadel_chogall'
    WHERE `entry`=46163 AND `ScriptName`='';

-- Restore the original commander at the foot of the Horde ramp and the Alliance successor at the upper camp.
UPDATE `creature` SET `position_x`=-4405.82,`position_y`=-4489.63,`position_z`=207.408,`orientation`=4.01426
    WHERE `guid`=153757 AND `id`=46117 AND `map`=0 AND `position_x` BETWEEN -4298.03 AND -4298.01;
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
    VALUES (910933,45796,0,4922,5472,1,1,-4396.04,-4434.55,287.291,1.595,600);

INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`VerifiedBuild`) VALUES (16974,1,46179,26972);
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (12090,16959),(12090,16974);
INSERT IGNORE INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`VerifiedBuild`)
    VALUES (12090,0,0,'I''m ready, commander, let''s head up.',46129,26972);
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (14,12090,16959,0,0,6,0,469,0,0,0,0,'','Citadel commander: Alliance introduction'),
    (14,12090,16974,0,0,6,0,67,0,0,0,0,'','Citadel commander: Horde introduction'),
    (15,12090,0,0,0,9,0,27502,0,0,0,0,'','Citadel commander: active Alliance escort'),
    (15,12090,0,0,0,31,1,3,46076,0,0,0,'','Citadel commander: Alliance squad leader'),
    (15,12090,0,0,1,9,0,27503,0,0,0,0,'','Citadel commander: active Horde escort'),
    (15,12090,0,0,1,31,1,3,46117,0,0,0,'','Citadel commander: Horde squad leader');

-- The matching 26972 broadcast text supplies the localized lines to both factions.
INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Sound`,`BroadcastTextID`,`comment`) VALUES
    (46114,0,0,'We should move out, $n. Up the ramp and then straight to Master Shaw.',12,0,100,0,46182,'Citadel: Alliance departure'),
    (46119,0,0,'Let''s move out quickly, $n. Up the ramp and straight to Garona.',12,0,100,0,46261,'Citadel: Horde departure'),
    (46114,1,0,'Wait! Do you hear something?',12,0,100,0,46187,'Citadel: Alliance halt'),
    (46119,1,0,'Wait! Do you hear something?',12,0,100,0,46187,'Citadel: Horde halt'),
    (46114,2,0,'Cho''gall!',12,0,100,0,39906,'Citadel: Alliance recognition'),
    (46119,2,0,'Cho''gall!',12,0,100,0,39906,'Citadel: Horde recognition'),
    (46114,3,0,'Kill him!',14,0,100,0,21256,'Citadel: Alliance attack'),
    (46119,3,0,'Kill him!',14,0,100,0,21256,'Citadel: Horde attack'),
    (46137,0,0,'Alliance soldiers! So bold, so cavalier.',14,0,100,23202,46243,'Citadel: Cho''gall addresses the Alliance'),
    (46163,0,0,'Horde scum! I was once like you.',14,0,100,0,46260,'Citadel: Cho''gall addresses the Horde'),
    (46137,1,0,'(Finish it! Finish them all!)',14,0,100,23205,46258,'Citadel: Alliance defeat'),
    (46163,1,0,'(Finish it! Finish them all!)',14,0,100,23205,46258,'Citadel: Horde defeat'),
    (46137,2,0,'Pathetic flesh!',14,0,100,23204,46259,'Citadel: Alliance dismissal'),
    (46163,2,0,'Pathetic flesh!',14,0,100,23204,46259,'Citadel: Horde dismissal');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (86032,'spell_twilight_citadel_backhand');
INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES (45796,27502),(45675,27503);
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (45796,27636),(45675,27638);

COMMIT;
