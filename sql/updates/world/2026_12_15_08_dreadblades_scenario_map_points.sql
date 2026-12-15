-- Fill the existing AzsunaArtifact scenario markers with their in-world encounter positions.
INSERT INTO `scenario_poi_points` (`criteriaTreeId`, `id`, `idx`, `x`, `y`)
SELECT `marker`.`criteriaTreeId`, `poi`.`BlobID`, 0, `marker`.`x`, `marker`.`y`
FROM (
    SELECT 46640 AS `criteriaTreeId`, -1211 AS `x`, 5803 AS `y` -- First Mate DeGauza, Horizon's Edge
    UNION ALL SELECT 46656, -1137, 6100 -- Eliza's first appearance at the temple
    UNION ALL SELECT 46671, -1151, 6114 -- Lord Brinebeard
    UNION ALL SELECT 46673, -1360, 6322 -- Eliza's approach trigger in the temple depths
    UNION ALL SELECT 46707, -1360, 6322 -- Eliza's final encounter
    UNION ALL SELECT 46691, -1353, 6307 -- Dreadblades object summoned after Eliza's defeat
) AS `marker`
JOIN `scenario_poi` AS `poi` ON `poi`.`criteriaTreeId` = `marker`.`criteriaTreeId`
    AND `poi`.`BlobID` = 0 AND `poi`.`MapID` = 1545 AND `poi`.`WorldMapAreaID` = 1053
WHERE NOT EXISTS (
    SELECT 1 FROM `scenario_poi_points` AS `point`
    WHERE `point`.`criteriaTreeId` = `poi`.`criteriaTreeId` AND `point`.`id` = `poi`.`BlobID`
);
