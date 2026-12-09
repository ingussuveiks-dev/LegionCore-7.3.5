-- Maximillian offers the original pair through the active inn's daily guest rotation.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,37162,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','Damsels and Dragons - Maximillian is the daily visitor'),
    (19,0,37237,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','A Hero''s Quest is Never Complete - Maximillian is the daily visitor');

UPDATE `quest_template_addon` SET `PrevQuestID`=37162 WHERE `ID`=37237 AND `PrevQuestID`=0;
UPDATE `quest_template` SET `ItemDrop1`=118624,`ItemDropQuantity1`=1 WHERE `ID` IN (37162,37237) AND `ItemDrop1`=0;

-- WoD placement 5644016 at the Blackrock Stadium gate, for Heroic and Mythic.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,
     `orientation`,`spawntimesecs`,`animprogress`,`state`)
VALUES
    (25990370,237469,1358,7307,7307,8388612,1,188.673,-418.678,110.882,3.61114,120,255,1);

UPDATE `gameobject_template` SET `Data30`=`Data1`
WHERE `entry`=237469 AND `type`=3 AND `Data1`=56761 AND `Data30`=0;

UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE `Entry`=56761 AND `Item`=118624 AND `QuestRequired`=1 AND `LootMode`=6;
