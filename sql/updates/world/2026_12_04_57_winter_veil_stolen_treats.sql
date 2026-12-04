START TRANSACTION;

-- The goober already casts 102781 when used. Remove its duplicate SmartAI cast.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=209497 AND `source_type`=1 AND `id`=0 AND `event_type`=64
  AND `action_type`=85 AND `action_param1`=102781;

UPDATE `gameobject_template` SET `AIName`=''
WHERE `entry`=209497 AND `AIName`='SmartGameObjectAI'
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=209497 AND `source_type`=1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (17,0,102781,0,0,9,0,7043,0,0,0,0,'','Stolen Treats: Alliance quest is active'),
    (17,0,102781,0,0,2,0,17662,1,0,1,0,'','Stolen Treats: no treats already carried'),
    (17,0,102781,0,1,9,0,6983,0,0,0,0,'','Stolen Treats: Horde quest is active'),
    (17,0,102781,0,1,2,0,17662,1,0,1,0,'','Stolen Treats: no treats already carried');

-- Record the quest item for native abandonment without giving it at acceptance.
UPDATE `quest_template` SET `ItemDrop1`=17662, `ItemDropQuantity1`=1
WHERE `ID` IN (6983,7043) AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;

COMMIT;
