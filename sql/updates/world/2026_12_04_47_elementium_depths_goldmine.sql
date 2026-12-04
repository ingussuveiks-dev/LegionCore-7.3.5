START TRANSACTION;

UPDATE `creature_template` SET `gossip_menu_id`=12133,`ScriptName`='npc_elementium_depths_goldmine'
    WHERE `entry`=46243 AND `gossip_menu_id`=0 AND `ScriptName`='';
UPDATE `creature_template` SET `VehicleId`=1193,`ScriptName`='npc_elementium_depths_mine_cart'
    WHERE `entry`=46485 AND `VehicleId`=0 AND `ScriptName`='';
UPDATE `creature_template` SET `gossip_menu_id`=12134 WHERE `entry`=46513 AND `gossip_menu_id`=0;
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=46513 AND `faction`=1;

INSERT IGNORE INTO `gossip_menu_option` (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`VerifiedBuild`) VALUES
    (12133,0,0,'Mr. Goldmine, I''m ready for that wild ride.',46613,26972);
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (15,12133,0,0,0,9,0,27720,0,0,0,0,'','Goldmine: start the accepted Alliance ride'),
    (15,12133,0,0,1,9,0,28885,0,0,0,0,'','Goldmine: start the accepted Horde ride'),
    (19,0,27742,0,0,8,0,27720,0,0,0,0,'','A Little on the Side: Alliance ride rewarded'),
    (19,0,27742,0,1,8,0,28885,0,0,0,0,'','A Little on the Side: Horde ride rewarded'),
    (19,0,27743,0,0,8,0,27720,0,0,0,0,'','While We''re Here: Alliance ride rewarded'),
    (19,0,27743,0,1,8,0,28885,0,0,0,0,'','While We''re Here: Horde ride rewarded');

INSERT IGNORE INTO `vehicle_template_accessory`
    (`EntryOrAura`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
    (46485,46472,1,1,'Elementium Depths mine cart - Initiate Goldmine',8,0);
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`,`add_npc_flag`) VALUES
    (46485,86626,1,0,0);
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (86625,'spell_elementium_depths_summon_cart');

INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Sound`,`BroadcastTextID`,`comment`) VALUES
    (46472,0,0,'Ooh, this is gonna be good!',12,0,100,11778,46672,'Goldmine: departure'),
    (46472,1,0,'Hang on!',12,0,100,11778,46673,'Goldmine: initial bend'),
    (46472,2,0,'OH NO!',14,0,100,2929,19042,'Goldmine: main descent'),
    (46472,3,0,'My totems!!!',14,0,100,2929,46675,'Goldmine: lost equipment'),
    (46472,4,0,'JUMP!!!',14,0,100,11778,46676,'Goldmine: rail end');

-- Restore the actual receiver at the original location below the last rail.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
    VALUES (910936,46513,0,4922,5474,1,1,-5459.33,-4458.47,327.956,5.81099,300);

COMMIT;
