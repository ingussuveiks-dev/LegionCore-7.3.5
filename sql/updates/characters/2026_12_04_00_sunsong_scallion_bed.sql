-- A planted daily Scallion plot keeps its normal daily-reset lifecycle after the quest is turned in.
CREATE TABLE IF NOT EXISTS `character_sunsong_scallion_bed` (
    `guid` bigint unsigned NOT NULL,
    `progress` int unsigned NOT NULL,
    PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
