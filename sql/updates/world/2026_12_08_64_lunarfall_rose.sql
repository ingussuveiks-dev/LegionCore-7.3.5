-- The quest's original chests and second Baros stage in Lunarfall.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,
     `orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25394007,233843,1159,7078,7086,2,1,'',1831.79,148.68,76.6034,0,0,0,0,1,45,255,1),
    (25394008,233843,1331,7078,7211,2,1,'',1831.79,148.68,76.6034,0,0,0,0,1,45,255,1),
    (25394009,233843,1158,7078,7085,2,1,'',1831.79,148.68,76.6034,0,0,0,0,1,45,255,1);

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT CASE `guid` WHEN 261342 THEN 25394010 WHEN 261139 THEN 25394011 WHEN 351727 THEN 25394012 END,
       84270,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
       `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`
FROM `creature` WHERE `id`=77209 AND `guid` IN (261342,261139,351727);

UPDATE `creature_template` SET `ScriptName`='npc_lunarfall_rose_baros'
WHERE `entry` IN (77209,84270) AND `ScriptName`='' AND `AIName` IN ('','SmartAI');

UPDATE `gameobject_template` SET `ScriptName`='go_lunarfall_rose'
WHERE `entry`=233843 AND `ScriptName`='';

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (4,54937,114779,0,0,9,0,36160,0,0,0,0,'condition_lunarfall_rose_owner','Azerothian Rose - active quest in own Lunarfall'),
    (19,0,36160,0,0,6,0,469,0,0,0,0,'condition_lunarfall_rose_owner','Offer at rank two or three of the owned Lunarfall');
