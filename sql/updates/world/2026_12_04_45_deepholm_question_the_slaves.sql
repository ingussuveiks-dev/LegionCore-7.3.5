START TRANSACTION;

-- The 42 player-facing placements each sit beside a distinct Enslaved Miner.
-- Entry 201969 belongs to the Pit of Saron. Use the original keyed entry in Deepholm.
UPDATE `gameobject` SET `id`=205098,`spawntimesecs`=120
    WHERE `id`=201969 AND `map`=646 AND `guid` BETWEEN 49276 AND 49317 AND `PhaseId`='';

-- These unphased copies predate the aligned placements. They have no event,
-- pool, script, or quest-visual references and overlap or miss the current miners.
DELETE FROM `gameobject` WHERE `map`=646 AND `id`=205098 AND `PhaseId`=''
    AND `guid` IN(48702,48703,48704,48705,48706,48707,48708,49099,49138,49139,49140,49141,
                 49142,49143,49144,49145,49146,49147,49148,49149,49151,49152,49178,49179);

UPDATE `creature_template` SET `ScriptName`='npc_deepholm_enslaved_miner'
    WHERE `entry`=44768 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template_addon` SET `emote`=233 WHERE `entry`=44768 AND `emote`=0;
UPDATE `creature` SET `spawntimesecs`=120 WHERE `id`=44768 AND `map`=646 AND `spawntimesecs`=600;

-- Source loot preserves the original one-key inventory cap without adding an objective.
UPDATE `quest_template` SET `ItemDrop1`=60739,`ItemDropQuantity1`=1
    WHERE `ID`=26261 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;
UPDATE `gameobject_loot_template` SET `Chance`=100
    WHERE `Entry`=205097 AND `Item`=60739 AND `QuestRequired`=1 AND `GroupId`=0;

INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
    (44768,0,0,'Thank you... I wish I could help you find the forgemaster.',12,0,100,44848,'Enslaved Miner: release'),
    (44768,0,1,'The forgemaster''s a terrible murderer. Are you sure you want to go looking for him?',12,0,100,44849,'Enslaved Miner: release'),
    (44768,0,2,'I just overheard that he''s not in the camp right now.',12,0,100,44850,'Enslaved Miner: release'),
    (44768,0,3,'The forgemaster is meeting with the Twilight leadership.',12,0,100,44851,'Enslaved Miner: release'),
    (44768,0,4,'I don''t know nothin'' bout no forgemaster.',12,0,100,44852,'Enslaved Miner: release'),
    (44768,0,5,'I heard the forgemaster keeps notes about his meetings.',12,0,100,44853,'Enslaved Miner: release');

COMMIT;
