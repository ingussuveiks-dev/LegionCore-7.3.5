START TRANSACTION;

-- Restore only the required council. Xeri'tac is optional in queued Normal and Heroic.
DELETE FROM `instance_encounters` WHERE `entry` = 1752 AND `difficulty` = -1;
INSERT INTO `instance_encounters` (`entry`, `difficulty`, `creditType`, `creditEntry`, `lastEncounterDungeon`, `comment`)
VALUES (1752, -1, 2, 83894, 0, 'Ancient Protectors, all three defeated');

COMMIT;
