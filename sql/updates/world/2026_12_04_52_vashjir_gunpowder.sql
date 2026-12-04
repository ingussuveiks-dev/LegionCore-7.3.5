START TRANSACTION;

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
    (910944,203113,0,4815,5070,1,1,-4744.13,3514.73,-110.71,0,0,0,0,1,300,100,1),
    (910945,203106,0,4815,5057,1,1,-4562.53,3467.7,-101.578,2.42601,0,0,0.936672,0.350207,300,255,1),
    (910946,203114,0,4815,5057,1,1,-4562.53,3467.7,-101.578,2.42601,0,0,0.936672,0.350207,300,255,1);

UPDATE `gameobject_loot_template` SET `Chance`=100
    WHERE `Entry`=203113 AND `Item`=55143 AND `QuestRequired`=1 AND `MinCount`=1 AND `MaxCount`=1;
UPDATE `gameobject_template` SET `ScriptName`='go_vashjir_samir_lit_bonfire'
    WHERE `entry`=203114 AND `type`=5 AND `ScriptName`='';

INSERT IGNORE INTO `spell_area` (`spell`,`area`,`quest_start`,`autocast`,`quest_start_status`)
    VALUES (76503,5057,25602,1,64);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,25358,0,0,8,0,25602,0,0,0,0,'','Nerve Tonic: Captain Samir has lit the fire'),
    (19,0,25459,0,0,8,0,25602,0,0,0,0,'','Ophidophobia: Captain Samir has lit the fire'),
    (19,0,25651,0,0,8,0,25602,0,0,0,0,'','Oh, the Insanity!: Captain Samir has lit the fire');

COMMIT;
