START TRANSACTION;

-- These encounters finish when their entire scripted boss group is defeated.
DELETE FROM `instance_encounters` WHERE `entry` IN (1748, 1754) AND `difficulty` = -1;
INSERT INTO `instance_encounters` (`entry`, `difficulty`, `creditType`, `creditEntry`, `lastEncounterDungeon`, `comment`) VALUES
(1748, -1, 2, 80816, 0, 'Grimrail Enforcers, all three defeated'),
(1754, -1, 2, 83612, 0, 'Skulloc, Koramar and Zoggosh defeated');

COMMIT;
