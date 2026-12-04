-- The original course instructor and her separately summoned serpent remain private to the trainee.
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_flight_instructor' WHERE `entry`=58444 AND `ScriptName`='';

-- Preserve native flight capability across the approach, boarding and guided route.
INSERT IGNORE INTO `creature_template_movement` (`CreatureId`, `Ground`, `Flight`)
VALUES (58441, 1, 2), (58442, 1, 2), (58443, 1, 2), (58445, 1, 2);
