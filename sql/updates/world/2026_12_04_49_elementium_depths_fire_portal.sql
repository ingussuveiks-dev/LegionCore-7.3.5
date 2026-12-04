START TRANSACTION;

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
    VALUES (910937,46611,0,4922,5474,1,1,-5100.06,-4356.16,297.202,2.37365,300);
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
    VALUES (910938,206300,0,4922,5474,1,1,-5100.06,-4356.16,297.202,0,0,0,0,1,120,255,1);

UPDATE `creature_template` SET `ScriptName`='npc_elementium_depths_magmatooth'
    WHERE `entry`=46611 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_loot_template` SET `Chance`=100
    WHERE `Entry`=46611 AND `Item`=62394 AND `QuestRequired`=1 AND `MinCount`=1 AND `MaxCount`=1;

INSERT IGNORE INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
    VALUES (86873,0,-5273.22,-4418.14,402.741,2.5748);
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (86873,'spell_elementium_depths_fire_portal');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,27745,0,0,8,0,27743,0,0,0,0,'','A Fiery Reunion: While We''re Here rewarded'),
    (19,0,27745,0,0,8,0,27744,0,0,0,0,'','A Fiery Reunion: Rune Ruination rewarded');

COMMIT;
