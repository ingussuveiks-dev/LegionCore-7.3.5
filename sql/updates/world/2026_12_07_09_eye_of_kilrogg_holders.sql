-- The original Eye Holders use personal loot. The item loot conditions already
-- select a chieftain's eye below five carried eyes and Kilrogg's eye thereafter.
UPDATE `gameobject_template` SET `Data1`=240570
WHERE `entry`=240570 AND `type`=3 AND `Data1`=0;

UPDATE `gameobject_loot_template` SET `QuestRequired`=1
WHERE `Entry`=240570 AND `Item` IN (122574,122575);

-- Keep the existing five-eye cut-off on the native guardian summon and require
-- the accepted quest. The same quest is required when the personal loot is built.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (4,240570,122574,0,0,9,0,38274,0,0,0,0,'','Eye Holder - active Eye of Kilrogg for the original eye'),
    (4,240570,122575,0,0,9,0,38274,0,0,0,0,'','Eye Holder - active Eye of Kilrogg for the chieftain eyes'),
    (22,1,240570,1,0,9,0,38274,0,0,0,0,'','Eye Holder - active Eye of Kilrogg for guardian summon');
