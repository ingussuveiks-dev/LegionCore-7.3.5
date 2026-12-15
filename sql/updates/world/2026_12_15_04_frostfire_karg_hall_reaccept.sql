-- Hunter's Hall Karg can reoffer 33785 after Return to the Pack.
-- The player-facing offer and accept checks are scoped to this questgiver.
INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`)
SELECT `id`, `quest` FROM `creature_questender`
WHERE `id` = 74238 AND `quest` = 33785;
