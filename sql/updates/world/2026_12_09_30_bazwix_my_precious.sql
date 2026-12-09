-- Use the original private Bazwix questgiver, receiver and treasure.
START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID`=34598
WHERE `ID`=34516 AND `PrevQuestID`=0;

UPDATE `creature_template` SET `ScriptName`='npc_wod_bazwix'
WHERE `entry` IN (79897,79899) AND `ScriptName`='' AND `AIName`='';

UPDATE `gameobject_template` SET `ScriptName`='go_wod_bazwix_treasure', `Data1`=34516
WHERE `entry`=230712 AND `type`=10 AND `Data10`=173248 AND `Data1`=0 AND `ScriptName`='';

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 79899,4,0,'',12,0,100,0,0,0,82456 ,'Bazwix - Quest accepted'
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=79899 AND `GroupID`=4);

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 79899,5,0,'',12,0,100,0,0,0,81950 ,'Bazwix - Treasure discovery'
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=79899 AND `GroupID`=5);

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 79899,6,0,'',12,0,100,0,0,0,81951 ,'Bazwix - My Precious'
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=79899 AND `GroupID`=6);

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 79897,0,0,'',12,0,100,0,0,0,81972 ,'Bazwix - Quest rewarded'
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=79897 AND `GroupID`=0);

COMMIT;
