-- Parvink and Nimi Brightcastle each offer one of their three Tanaan dailies.
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
    (96147, 39581), (96147, 39582), (96147, 39586),
    (93396, 39519), (93396, 39529), (93396, 39532)
ON DUPLICATE KEY UPDATE `quest` = VALUES(`quest`);

INSERT INTO `pool_template` (`entry`, `max_limit`, `description`) VALUES
    (66000, 1, 'Tanaan Jungle - Parvink daily'),
    (66001, 1, 'Tanaan Jungle - Nimi Brightcastle daily')
ON DUPLICATE KEY UPDATE `max_limit` = VALUES(`max_limit`), `description` = VALUES(`description`);

INSERT INTO `pool_quest` (`entry`, `pool_entry`, `description`) VALUES
    (39581, 66000, 'Demonslayer of Tanaan (Alliance)'),
    (39582, 66000, 'Tooth and Claw (Alliance)'),
    (39586, 66000, 'Bringing Down the Iron Horde (Alliance)'),
    (39519, 66001, 'Demonslayer of Tanaan (Horde)'),
    (39529, 66001, 'Tooth and Claw (Horde)'),
    (39532, 66001, 'Bringing Down the Iron Horde (Horde)')
ON DUPLICATE KEY UPDATE `pool_entry` = VALUES(`pool_entry`), `description` = VALUES(`description`);
