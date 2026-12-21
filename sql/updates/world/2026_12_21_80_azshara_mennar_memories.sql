-- The carried ring is passive. The matching detection aura enables Kalytha on the lakeshore.
INSERT IGNORE INTO `spell_area` (`spell`,`area`,`quest_start`,`autocast`,`quest_start_status`)
VALUES (67717,1234,14215,1,8),(67704,1234,14215,0,8);

INSERT IGNORE INTO `creature_addon` (`guid`,`auras`) VALUES (250494,'54500');

INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`)
VALUES (35595,1,35897);
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (35595,35595);

UPDATE `gossip_menu_option` SET `OptionBroadcastTextID`=35898
WHERE `MenuID`=35595 AND `OptionID`=0 AND `OptionBroadcastTextID`=0;
UPDATE `creature_text` SET `BroadcastTextID`=35870
WHERE `CreatureID`=35567 AND `GroupID`=0 AND `ID`=0 AND `BroadcastTextID`=0;

-- Recheck the state at selection as well as when building the menu.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (15,35567,0,0,0,1,0,67717,0,0,0,0,'','Kalytha: attuned to the spirit'),
    (15,35567,0,0,0,2,0,48835,1,0,0,0,'','Kalytha: carried ring'),
    (15,35595,0,0,0,9,0,14215,0,0,0,0,'','Selwyn: active Memories of the Dead'),
    (15,35595,0,0,0,1,0,67704,0,0,0,0,'','Selwyn: the active memory'),
    (15,35595,0,0,0,2,0,48835,1,0,0,0,'','Selwyn: carried ring'),
    (22,1,35567,0,0,9,0,14215,0,0,0,0,'','Kalytha selection: active Memories of the Dead'),
    (22,1,35567,0,0,1,0,67717,0,0,0,0,'','Kalytha selection: attuned to the spirit'),
    (22,1,35567,0,0,2,0,48835,1,0,0,0,'','Kalytha selection: carried ring'),
    (22,1,35595,0,0,9,0,14215,0,0,0,0,'','Selwyn selection: active Memories of the Dead'),
    (22,1,35595,0,0,1,0,67704,0,0,0,0,'','Selwyn selection: the active memory'),
    (22,1,35595,0,0,2,0,48835,1,0,0,0,'','Selwyn selection: carried ring');

-- Selwyn's native spell removes the memory with effect 0 and credits its visitor with effect 1.
INSERT INTO `spell_scripts` (`id`,`effIndex`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`)
SELECT 67776,0,0,14,67704,0,0,0,0,0,0
WHERE NOT EXISTS (SELECT 1 FROM `spell_scripts` WHERE `id`=67776 AND `effIndex`=0 AND `command`=14 AND `datalong`=67704 AND `datalong2`=0);

UPDATE `smart_scripts`
SET `action_type`=11, `action_param1`=67776, `action_param2`=16,
    `comment`='Archmage Selwyn - Gossip selection - Cast the native memory exit'
WHERE `entryorguid`=35595 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=62
    AND `event_param1`=35595 AND `event_param2`=0 AND `action_type`=28 AND `action_param1`=67704 AND `target_type`=7;
UPDATE `smart_scripts`
SET `action_type`=72, `action_param1`=0, `comment`='Archmage Selwyn - Link - Close gossip'
WHERE `entryorguid`=35595 AND `source_type`=0 AND `id`=1 AND `event_type`=61
    AND `action_type`=33 AND `action_param1`=35593 AND `target_type`=7;
