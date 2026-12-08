-- Restore Al'Abas's original lamp exchanges and Griftah's replacement stock.
START TRANSACTION;

UPDATE `quest_template` SET `QuestType`=2 WHERE `ID`=47606 AND `QuestType`=1;

INSERT IGNORE INTO `quest_template_addon` (`ID`,`AllowableClasses`,`PrevQuestID`)
VALUES (47606,8,47605),(47607,8,47606);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
VALUES (123087,47606),(123087,47607);

INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`type`)
VALUES (103792,15,151131,1),(103792,16,151143,1),(103792,17,151144,1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,47606,0,0,22,0,1220,0,0,0,0,'','Loyalty - Broken Isles Dalaran'),
    (19,0,47606,0,0,23,0,8011,0,0,0,0,'','Loyalty - Hall of Shadows'),
    (19,0,47606,0,0,2,0,151131,1,0,0,0,'','Loyalty - carry the original lamp'),
    (19,0,47607,0,0,22,0,1220,0,0,0,0,'','High Fash-Djinn - Broken Isles Dalaran'),
    (19,0,47607,0,0,23,0,8011,0,0,0,0,'','High Fash-Djinn - Hall of Shadows'),
    (19,0,47607,0,0,2,0,151143,1,0,0,0,'','High Fash-Djinn - carry the Shining Lamp'),
    (25,103792,151131,0,0,15,0,8,0,0,0,0,'','Griftah replacement lamp - Rogue'),
    (25,103792,151131,0,0,8,0,47605,0,0,0,0,'','Griftah replacement lamp - original reward'),
    (25,103792,151131,0,0,8,0,47606,0,0,1,0,'','Griftah replacement lamp - upgrade pending'),
    (25,103792,151131,0,0,2,0,151131,1,1,1,0,'','Griftah replacement lamp - no existing original lamp'),
    (25,103792,151143,0,0,15,0,8,0,0,0,0,'','Griftah replacement Shining Lamp - Rogue'),
    (25,103792,151143,0,0,8,0,47606,0,0,0,0,'','Griftah replacement Shining Lamp - Loyalty rewarded'),
    (25,103792,151143,0,0,8,0,47607,0,0,1,0,'','Griftah replacement Shining Lamp - final upgrade pending'),
    (25,103792,151143,0,0,2,0,151143,1,1,1,0,'','Griftah replacement Shining Lamp - no existing Shining Lamp'),
    (25,103792,151144,0,0,15,0,8,0,0,0,0,'','Griftah replacement Gleaming Lamp - Rogue'),
    (25,103792,151144,0,0,8,0,47607,0,0,0,0,'','Griftah replacement Gleaming Lamp - High Fash-Djinn rewarded'),
    (25,103792,151144,0,0,2,0,151144,1,1,1,0,'','Griftah replacement Gleaming Lamp - no existing Gleaming Lamp');

COMMIT;
