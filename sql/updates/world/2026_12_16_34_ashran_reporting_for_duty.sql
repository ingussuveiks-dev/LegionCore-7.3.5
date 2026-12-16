-- The 26124 English locale identifies the replacement briefing NPCs.
UPDATE `quest_template` q
JOIN `quest_template_locale` l ON l.`ID` = q.`ID` AND l.`locale` = 'enUS'
SET q.`LogDescription` = l.`LogDescription`
WHERE q.`ID` IN (36130, 36133, 36197, 36198);

UPDATE `quest_objectives` o
JOIN `quest_objectives_locale` l ON l.`ID` = o.`ID` AND l.`QuestId` = o.`QuestID` AND l.`locale` = 'enUS'
SET o.`Description` = l.`Description`
WHERE (o.`ID`, o.`QuestID`) IN ((274341, 36130), (274422, 36197));

UPDATE `quest_template` SET `RewardNextQuest` = 36197 WHERE `ID` = 36196 AND `RewardNextQuest` = 36130;
UPDATE `quest_template_addon` SET `NextQuestID` = 36197 WHERE `ID` = 36196 AND `NextQuestID` = 36130;
UPDATE `quest_template_addon` SET `PrevQuestID` = 36196 WHERE `ID` = 36197 AND `PrevQuestID` = 0;

-- 94864 is the Warspear questgiver. The Gorgrond pet trainer uses 83837.
UPDATE `creature_template`
SET `ScriptName` = 'npc_ashran_cymre_brightblade', `npcflag` = `npcflag` | 3,
    `faction` = 1602, `minlevel` = 100, `maxlevel` = 100, `unit_flags` = `unit_flags` | 32768
WHERE `entry` = 94864;

-- Quest POI 36197/274422 locates Cymre between the Warspear Reliquary Knights.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
                        `position_x`, `position_y`, `position_z`, `orientation`)
SELECT 14770344, 94864, 1191, 6941, 7099, 33554432, 1, 4971, -4106, 44.36, 5.28
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id` = 94864 AND `map` = 1191);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((84223, 36133), (88448, 36198));
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (88682, 36133), (94864, 36198);
