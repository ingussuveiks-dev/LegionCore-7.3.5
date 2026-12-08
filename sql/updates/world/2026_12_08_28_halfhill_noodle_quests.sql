START TRANSACTION;

UPDATE `creature_template`
SET `ScriptName` = 'npc_halfhill_noodle_queue'
WHERE `entry` = 64231 AND `AIName` = '' AND `ScriptName` = '';

-- The single indoor Sungshin belongs to both native versions of the scenario.
UPDATE `creature`
SET `spawnMask` = 6144
WHERE `guid` = 146894915 AND `id` = 73316 AND `map` = 1157 AND `spawnMask` = 0;

UPDATE `quest_template_addon`
SET `PrevQuestID` = 33027
WHERE `ID` IN (33146, 33358) AND `PrevQuestID` = 0;

COMMIT;
