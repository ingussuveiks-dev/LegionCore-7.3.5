-- Restore the two Captain Saeed selections and the original Ultris encounter.
START TRANSACTION;
SET @ultris_escort := (
    (SELECT COUNT(*)=2 AND SUM((ID=254431 AND ObjectID=19554 AND StorageIndex=0) OR
        (ID=254432 AND ObjectID=20985 AND StorageIndex=1))=2 FROM `quest_objectives` WHERE QuestID=10439 AND `Type`=0 AND Amount=1)
    AND EXISTS (SELECT 1 FROM `quest_template_addon` WHERE ID=10439 AND PrevQuestID=10438)
    AND (SELECT COUNT(*)=2 AND SUM(map=530 AND ((guid=27379 AND id=20985) OR (guid=23634 AND id=19554)))=2
        FROM `creature` WHERE guid IN(27379,23634))
    AND (SELECT COUNT(*)=3 AND SUM(ScriptName='' AND ((entry=20985 AND AIName='SmartAI' AND gossip_menu_id=8228) OR
        (entry=19554 AND AIName='' AND unit_flags=33555264) OR (entry=21780 AND AIName='')))=3
        FROM `creature_template` WHERE entry IN(20985,19554,21780))
    AND (SELECT COUNT(*)=1 AND SUM(entryorguid=20985 AND id=1 AND link=0 AND event_type=62 AND event_param1=8228
        AND action_type=33 AND action_param1=20985 AND target_type=7)=1 FROM `smart_scripts`
        WHERE entryorguid IN (19554,20985,-23634,-27379) AND source_type=0)
    AND (SELECT COUNT(*)=1 AND SUM(MenuID=8228 AND TextID=10229)=1 FROM `gossip_menu` WHERE MenuID IN(8228,8230))
    AND NOT EXISTS (SELECT 1 FROM `gossip_menu_option` WHERE MenuID IN(8228,8230))
    AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE CreatureID IN(20985,19554))
);

UPDATE `creature_template` SET AIName='',ScriptName='npc_netherstorm_saeed' WHERE @ultris_escort=1 AND entry=20985;
UPDATE `creature_template` SET ScriptName='npc_netherstorm_dimensius' WHERE @ultris_escort=1 AND entry=19554;
UPDATE `creature_template` SET ScriptName='npc_netherstorm_dimensius_feeder' WHERE @ultris_escort=1 AND entry=21780;
DELETE FROM `smart_scripts` WHERE @ultris_escort=1 AND entryorguid=20985 AND source_type=0 AND id=1;

INSERT INTO `gossip_menu` (MenuID,TextID) SELECT 8230,10232 WHERE @ultris_escort=1;
INSERT INTO `gossip_menu_option` (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID)
SELECT 8228,0,0,'I am that fleshling, Saeed. Let''s go!',18639 WHERE @ultris_escort=1
UNION ALL SELECT 8230,0,0,'I am ready. Let''s make history!',18641 WHERE @ultris_escort=1;

INSERT INTO `creature_text` (CreatureID,GroupID,ID,`Text`,`Type`,Language,Probability,Emote,BroadcastTextID,`comment`)
SELECT 20985,0,0,'Move out!',12,0,100,15,18642,'Captain Saeed - Departure' WHERE @ultris_escort=1
UNION ALL SELECT 20985,1,0,'Tell me when you are ready.',12,0,100,0,18643,'Captain Saeed - Await the command' WHERE @ultris_escort=1
UNION ALL SELECT 20985,2,0,'For the Protectorate!',12,0,100,0,18644,'Captain Saeed - Charge' WHERE @ultris_escort=1
UNION ALL SELECT 20985,3,0,'Your time has come, Dimensius!',12,0,100,0,18645,'Captain Saeed - Challenge Dimensius' WHERE @ultris_escort=1
UNION ALL SELECT 19554,0,0,'Dimensius is infinite!',14,0,100,0,18647,'Dimensius - Awakening' WHERE @ultris_escort=1;

UPDATE `creature_text` SET `Text`='Saeed is directly east of here.',`Type`=15,Probability=100,BroadcastTextID=18634,
    `comment`='Professor Dabiri - Direct the player to Captain Saeed'
    WHERE @ultris_escort=1 AND CreatureID=20907 AND GroupID=0 AND ID=0 AND BroadcastTextID=5156;

SET @ultris_escort := NULL;
COMMIT;
