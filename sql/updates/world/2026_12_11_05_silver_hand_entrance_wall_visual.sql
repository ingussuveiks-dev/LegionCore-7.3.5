-- The Silver Hand (42120): initialize the first crypt entrance's shadow wall.
-- Travard removes these auras from this actor when the entrance opens.
INSERT INTO `creature_addon` (`guid`, `auras`)
SELECT `guid`, '200181 204891'
FROM `creature`
WHERE `guid` = 361932 AND `id` = 106094 AND `map` = 1539 AND `PhaseId` = '5738'
ON DUPLICATE KEY UPDATE `auras` = TRIM(CONCAT_WS(' ', NULLIF(TRIM(`creature_addon`.`auras`), ''),
    IF(FIND_IN_SET('200181', REPLACE(COALESCE(`creature_addon`.`auras`, ''), ' ', ',')), NULL, '200181'),
    IF(FIND_IN_SET('204891', REPLACE(COALESCE(`creature_addon`.`auras`, ''), ' ', ',')), NULL, '204891')));
