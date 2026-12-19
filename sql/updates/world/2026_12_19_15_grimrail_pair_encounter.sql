START TRANSACTION;

-- Railmaster Rocketspark represents this encounter, but both bosses must die to earn credit.
DELETE FROM `instance_encounters` WHERE `entry` = 1715 AND `difficulty` = -1;
INSERT INTO `instance_encounters` (`entry`, `difficulty`, `creditType`, `creditEntry`, `lastEncounterDungeon`, `comment`)
VALUES (1715, -1, 2, 77803, 0, 'Rocketspark and Borka both defeated');

COMMIT;
