-- Keep the phase 7608 transport and its Rehgar accessory. Remove the unphased copy of the same vehicle.
DELETE duplicate FROM `creature` duplicate
JOIN `creature` native ON native.`guid` = 371052 AND native.`id` = 103863
    AND native.`map` = 1469 AND native.`PhaseId` = '7608'
WHERE duplicate.`guid` = 14654448 AND duplicate.`id` = 103863
    AND duplicate.`map` = native.`map` AND duplicate.`zoneId` = native.`zoneId`
    AND duplicate.`areaId` = native.`areaId` AND duplicate.`PhaseId` = '';
