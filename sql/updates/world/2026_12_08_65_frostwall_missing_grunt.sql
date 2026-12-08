-- Dul'zak's original offer, discovery objective and Bloody Blade handoff.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
    (25394013,84787,1153,7004,7103,2,1,'',5606,4447,130.549,1.09613,300),
    (25394014,84787,1330,7004,7210,2,1,'',5606,4447,130.190,1.09613,300);

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
     `spawntimesecs`,`animprogress`,`state`)
VALUES
    (25394015,233956,1153,7004,7103,2,1,'',5557,4608,141.716,0,0,0,0,1,300,255,1),
    (25394016,233956,1330,7004,7210,2,1,'',5557,4608,141.169,0,0,0,0,1,300,255,1),
    (25394017,233956,1152,7004,7096,2,1,'',5557,4608,138.435,0,0,0,0,1,300,255,1);

UPDATE `creature_template` SET `ScriptName`='npc_frostwall_dulzak'
WHERE `entry`=84787 AND `ScriptName`='' AND `AIName`='';

UPDATE `gameobject_template` SET `ScriptName`='go_frostwall_bloody_blade'
WHERE `entry`=233956 AND `ScriptName`='' AND `AIName`='';

INSERT IGNORE INTO `gameobject_questender` (`id`,`quest`) VALUES (233956,36261);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,36261,0,0,6,0,67,0,0,0,0,'condition_frostwall_campaign_owner','Missing Grunt - owner of rank two or three Frostwall'),
    (19,0,36242,0,0,6,0,67,0,0,0,0,'condition_frostwall_campaign_owner','Where There Is Smoke - owner of Frostwall');
