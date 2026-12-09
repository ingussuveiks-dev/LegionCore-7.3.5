-- The 26972 quest pins identify the blueprint at each Frostwall tier.
DELETE FROM `gameobject` WHERE `id`=231012 AND `guid` BETWEEN 25394100 AND 25394102;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
    `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
    `spawntimesecs`,`animprogress`,`AiID`,`state`,`isActive`,`personal_size`)
VALUES
    (25394100,231012,1152,7004,7096,2,1,'',5579,4465,130.368,0,0,0,0,1,0,255,0,1,0,0),
    (25394101,231012,1153,7004,7103,2,1,'',5579,4465,130.368,0,0,0,0,1,0,255,0,1,0,0),
    (25394102,231012,1330,7004,7210,2,1,'',5572,4456,130.368,0,0,0,0,1,0,255,0,1,0,0);

-- Both quests already declare 111956 as their single required quest drop.
UPDATE `gameobject_loot_template` SET `QuestRequired`=1 WHERE `Entry`=53300 AND `Item`=111956;

-- An owner can collect a replacement after abandoning the quest or losing the unlearned blueprint.
UPDATE `gameobject_template` SET `Data3`=0 WHERE `entry` IN (231012,231855) AND `type`=3 AND `Data1`=53300;
UPDATE `gameobject` SET `spawntimesecs`=0 WHERE `guid`=133282 AND `id`=231855 AND `map`=1158;
