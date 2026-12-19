-- Khadgar sends the player from the Bladefury camp to the paid faction shipyard.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) VALUES (90233, 37841);

-- Historical map pins converted with the native WorldMapArea bounds and measured on the child terrain.
INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
(25394107, 92213, 1473, 6719, 7706, 1, 1, '', 2204.82, 419.55, 5.9669, 3.96, 120),
(25394108, 92213, 1474, 6720, 7703, 1, 1, '', 5286.50, 5005.39, 5.0227, 6.20, 120);

-- Keep the existing objective 277311/85462 and the shared native receiver relation.
UPDATE `quest_objectives` SET `Description`='Construct the garrison shipyard.'
WHERE `ID`=277311 AND `QuestID`=37841 AND `Type`=0 AND `ObjectID`=85462 AND `Amount`=1;

UPDATE `quest_template`
SET `LogDescription`='Build a shipyard with your faction leader and meet Khadgar at the finished docks.',
    `QuestDescription`='Gul''dan has assumed command of the Iron Horde. Ready your garrison to return to Tanaan Jungle. Your faction leader will help you build a shipyard. Khadgar will meet you when the docks are ready.'
WHERE `ID`=37841;
