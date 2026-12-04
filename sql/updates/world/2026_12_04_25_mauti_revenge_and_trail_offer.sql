-- Grent offers the Alliance revenge quest after Track the Tracker, as on the Horde route.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (52346,29115), (52234,29116), (52234,29228);

-- The native 26972 launch spell starts 29116 for Alliance and 29228 for Horde.
DELETE FROM `disables` WHERE `sourceType`=1 AND `entry`=29116 AND `flags`=0 AND `comment`='Deprecated quest: Follow That Cat';
UPDATE `quest_template` SET `RewardSpell`=96862 WHERE `ID` IN (29115,29227) AND `RewardSpell`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=29115 WHERE `ID`=29116 AND `PrevQuestID`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=29227 WHERE `ID`=29228 AND `PrevQuestID`=0;

-- Existing alternate logs retain their receiver and count as the same branch.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=29116 WHERE `ID` IN (29116,29118) AND `ExclusiveGroup`=0;
UPDATE `quest_template_addon` SET `ExclusiveGroup`=29228 WHERE `ID` IN (29228,29229) AND `ExclusiveGroup`=0;

-- Keep the five-second corpse action and replace the unscoped death links.
UPDATE `creature_template` SET `ScriptName`='npc_stranglethorn_mauti_decoy' WHERE `entry`=52349 AND `AIName`='SmartAI' AND `ScriptName`='';
DELETE FROM `smart_scripts` WHERE `entryorguid`=52349 AND `source_type`=0 AND
    ((`id`=1 AND `event_type`=6 AND `action_type`=15 AND `action_param1`=29227) OR
     (`id`=2 AND `event_type`=61 AND `action_type`=15 AND `action_param1`=29115) OR
     (`id`=3 AND `event_type`=61 AND `action_type`=85 AND `action_param1`=96747));

-- Keep both native quest-start effects and resolve a legitimate player's reward self-cast.
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (96862,'spell_stranglethorn_mauti_trail_offer');
