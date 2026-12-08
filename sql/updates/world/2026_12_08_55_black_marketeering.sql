-- Mister Knuckles sends the player to their own garrison after taking the shipment.
UPDATE `quest_template_addon` SET `PrevQuestID`=39278
WHERE `ID`=39299 AND `PrevQuestID`=0;

-- Zhang stands by each level-three town hall mailbox. NPC flag 2 bit 7 is the view-only service.
INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag2`)
VALUES
    (25393991, 94829, 1153, 7004, 7103, 2, 1, '', 5582, 4570, 136.462, 1.57, 300, 128),
    (25393992, 94829, 1159, 7078, 7086, 2, 1, '', 1930, 293, 88.967, 3.14, 300, 128);
