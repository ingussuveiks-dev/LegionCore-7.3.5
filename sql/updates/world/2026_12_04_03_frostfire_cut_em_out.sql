-- Cut 'Em Out! uses the native Bloodstained Skinning Knife and its nearest-corpse transform.
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 171204, 'spell_frostfire_cut_clefthoof_hide'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` = 171204 AND `ScriptName` = 'spell_frostfire_cut_clefthoof_hide');

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 13, 1, 171204, 0, 0, 31, 0, 3, 72162, 0, 0, 0, 'condition_frostfire_clefthoof_corpse',
    'Cut Em Out - nearest uncut and eligible Wooly Clefthoof corpse'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceGroup` = 1
    AND `SourceEntry` = 171204 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 31
    AND `ConditionTarget` = 0 AND `ConditionValue1` = 3 AND `ConditionValue2` = 72162 AND `ConditionValue3` = 0);

-- Keep the existing type, visual, lock and personal-loot policy. Qualify its original pitch loot.
UPDATE `gameobject_template`
SET `Data8` = 36516, `questItem1` = 116351
WHERE `entry` = 235888 AND `type` = 3 AND `displayId` = 8087 AND `Data0` = 43 AND `Data1` = 235888
 AND `Data8` = 0 AND `questItem1` = 0;

-- Restore collection at the documented Sootstained Mining Camp ravine.
-- Positions are reconstructed on the 26972 camp terrain and remain shared with native personal loot.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
    `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
VALUES
    (25190501,235888,1116,6720,6850,1,1,6682,5971,126.715,0,1,120,255,1),
    (25190502,235888,1116,6720,6850,1,1,6680,5989,126.718,0,1,120,255,1),
    (25190503,235888,1116,6720,6850,1,1,6662,5970,127.009,0,1,120,255,1),
    (25190504,235888,1116,6720,6850,1,1,6658,5985,125.928,0,1,120,255,1),
    (25190505,235888,1116,6720,6850,1,1,6646,5969,126.786,0,1,120,255,1),
    (25190506,235888,1116,6720,6850,1,1,6635,5974,131.929,0,1,120,255,1),
    (25190507,235888,1116,6720,6850,1,1,6618,5971,135.876,0,1,120,255,1),
    (25190508,235888,1116,6720,6850,1,1,6604,5973,136.583,0,1,120,255,1),
    (25190509,235888,1116,6720,6850,1,1,6594,5949,127.016,0,1,120,255,1),
    (25190510,235888,1116,6720,6850,1,1,6605,5935,126.715,0,1,120,255,1),
    (25190511,235888,1116,6720,6850,1,1,6621,5932,131.013,0,1,120,255,1),
    (25190512,235888,1116,6720,6850,1,1,6635,5940,126.715,0,1,120,255,1),
    (25190513,235888,1116,6720,6850,1,1,6638,5912,131.110,0,1,120,255,1),
    (25190514,235888,1116,6720,6850,1,1,6602,5910,131.202,0,1,120,255,1),
    (25190515,235888,1116,6720,6850,1,1,6577,5916,126.507,0,1,120,255,1)
ON DUPLICATE KEY UPDATE `guid` = `guid`;

-- Both collected materials belong to this quest attempt, like its issued knife.
UPDATE `quest_template`
SET `ItemDrop2` = 116195, `ItemDrop3` = 116351, `ItemDropQuantity2` = 0, `ItemDropQuantity3` = 0
WHERE `ID` = 36516 AND `ItemDrop1` = 116246 AND `ItemDrop2` = 0 AND `ItemDrop3` = 0;
