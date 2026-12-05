-- Four offers from the two restored inn guests use the native daily reset and active building.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,37164,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','The Huntresses - Cowled Ranger is the daily visitor'),
    (19,0,37167,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','And No Maces - Lonika is the daily visitor'),
    (19,0,37239,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','Fate of the Fallen - Cowled Ranger is the daily visitor'),
    (19,0,37242,0,0,43,0,5,1,0,0,0,'condition_draenor_inn_guest','Learning Is Painful - Lonika is the daily visitor');

UPDATE `quest_template_addon` SET `PrevQuestID`=37164 WHERE `ID`=37239 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=37167 WHERE `ID`=37242 AND `PrevQuestID`=0;

UPDATE `quest_template` SET `ItemDrop1`=118626,`ItemDropQuantity1`=1 WHERE `ID` IN (37164,37239) AND `ItemDrop1`=0;
UPDATE `quest_template` SET `ItemDrop1`=118643,`ItemDropQuantity1`=1 WHERE `ID` IN (37167,37242) AND `ItemDrop1`=0;

-- The original containers, locations and quest-only loot apply in Heroic and Mythic dungeons.
UPDATE `gameobject` SET `spawnMask`=8388612
WHERE (`guid`,`id`,`map`) IN ((105382,237471,1176),(25700079,237474,1208),(25700080,237474,1208));

UPDATE `gameobject_template` SET `Data30`=`Data1`
WHERE (`entry`,`Data1`) IN ((237471,56763),(237474,56766)) AND `type`=3 AND `Data30`=0;

UPDATE `gameobject_loot_template` SET `Chance`=100
WHERE (`Entry`,`Item`) IN ((56763,118626),(56766,118643)) AND `QuestRequired`=1 AND `LootMode`=6;
