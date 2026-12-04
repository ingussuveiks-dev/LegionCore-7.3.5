-- Restore the six absent checkpoints at the retained 26972 quest POI coordinates.
-- Keep the four existing balloons and their native 58479 seat-0 flag.
INSERT IGNORE INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`)
VALUES
    (402810,58438,870,5785,6022,1,1,'',1827,-2790,171,5.93412,600,393941),
    (402811,58438,870,5785,6022,1,1,'',2232,-2703,138,0.226893,600,393941),
    (402812,58438,870,5785,6012,1,1,'',2488,-2796,137,5.53646,600,393941),
    (402813,58438,870,5785,6022,1,1,'',1983,-3164,148,0.547928,600,393941),
    (402814,58438,870,5785,6022,1,1,'',1697,-3164,175,5.99316,600,393941),
    (402815,58438,870,5785,6022,1,1,'',1273,-3220,183,0.488692,600,393941);

UPDATE `creature_template` SET `ScriptName`='npc_arboretum_checkpoint_flag'
    WHERE `entry`=58479 AND `ScriptName`='';

-- Keep the native seat, but never let a player click to take the flag's place.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
    `ErrorTextId`,`ScriptName`,`Comment`)
VALUES (18,58438,46598,0,0,31,0,3,58479,0,0,0,'','The checkpoint seat belongs to its race flag');
