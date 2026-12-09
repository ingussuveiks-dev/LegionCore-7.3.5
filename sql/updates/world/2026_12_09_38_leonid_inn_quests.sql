-- Leonid offers these quests from the active inn's daily guest rotation.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,37154,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','The Cure for Death - Leonid is the daily visitor'),
    (19,0,37233,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','Vessel of Virtue - Leonid is the daily visitor');

UPDATE `quest_template_addon` SET `PrevQuestID`=37154 WHERE `ID`=37233 AND `PrevQuestID`=0;
UPDATE `quest_template` SET `ItemDrop1`=118620,`ItemDropQuantity1`=1 WHERE `ID` IN (37154,37233) AND `ItemDrop1`=0;

-- Western Transept. Position reconstructed from the six 237465 pins and 26972 navigation mesh.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25990372,237465,1182,6912,6912,8388612,1,1910.7575,3231.68875,30.45,0,120,255,1);

UPDATE `gameobject_template` SET `Data30`=`Data1`
WHERE `entry`=237465 AND `type`=3 AND `Data1`=56757 AND `Data30`=0;

UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=56757 AND `Item`=118620 AND `QuestRequired`=1 AND `LootMode`=6;
