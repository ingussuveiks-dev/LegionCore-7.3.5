CREATE TABLE IF NOT EXISTS `character_sunsong_garden` (
    `guid` bigint unsigned NOT NULL,
    `plot` tinyint unsigned NOT NULL,
    `seed` int unsigned NOT NULL,
    `readyAt` bigint unsigned NOT NULL,
    PRIMARY KEY (`guid`, `plot`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
