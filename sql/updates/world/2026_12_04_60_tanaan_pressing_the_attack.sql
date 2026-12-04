-- Vindicator Krethos already receives the Alliance daily at Lion's Watch.
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (90974, 39574)
ON DUPLICATE KEY UPDATE `quest` = VALUES(`quest`);
