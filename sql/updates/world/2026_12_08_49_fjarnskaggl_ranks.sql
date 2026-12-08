-- Match the existing loot prerequisites for characters who already have a
-- trowel or journal page in their bags.
UPDATE `quest_template_addon`
SET `PrevQuestID`=CASE `ID` WHEN 40030 THEN 40029 WHEN 40032 THEN 40031 END
WHERE `ID` IN (40030,40032) AND `PrevQuestID`=0;

-- Retain the native stockpile, menu and Torgus fight. Perform the offering
-- after a successful summon and only once for a shared ongoing encounter.
UPDATE `gameobject_template`
SET `AIName`='', `ScriptName`='go_wind_worn_cairn'
WHERE `entry`=244844 AND `type`=2 AND `Data3`=18853
  AND `AIName`='SmartGameObjectAI' AND `ScriptName`='';

DELETE FROM `smart_scripts`
WHERE `entryorguid`=244844 AND `source_type`=1 AND
    ((`id`=0 AND `link`=1 AND `event_type`=62 AND `event_param1`=18853 AND
      `action_type`=12 AND `action_param1`=98197) OR
     (`id`=1 AND `event_type`=61 AND `action_type`=57 AND
      `action_param1`=124104 AND `action_param2`=20));

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=244844 AND
    `SourceId`=1 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=29 AND
    `ConditionTarget`=0 AND `ConditionValue1`=98197 AND `ConditionValue2`=40 AND `NegativeCondition`=1;

-- The original choice uses 99986. Restore its preceding descriptive text.
INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`VerifiedBuild`)
VALUES (27459,1,99985,26972);

INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`)
SELECT 18853, `ID` FROM `npc_text`
WHERE `ID`=27459 AND `BroadcastTextID0`=99985;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (15,18853,0,0,0,2,0,124104,20,0,0,0,'','Wind-Worn Cairn: offering requires twenty carried Fjarnskaggl');
