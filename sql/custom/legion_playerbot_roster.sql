-- Optional Legion player-bot roster. Run offline against the configured characters database.
-- The caller supplies @legionbot_account for the dedicated existing bot-only auth account.
-- GUID and name conflicts are skipped. Only rows from the original roster
-- are eligible for the naming correction.
START TRANSACTION;

UPDATE `characters` AS bot
LEFT JOIN `characters` AS existing
    ON existing.name = CONCAT(IF(bot.guid < 910036, 'Legionav', 'Legionhv'), RIGHT(bot.name, 2))
SET bot.name = CONCAT(IF(bot.guid < 910036, 'Legionav', 'Legionhv'), RIGHT(bot.name, 2)),
    bot.at_login = bot.at_login & ~1
WHERE bot.account = @legionbot_account AND bot.online = 0 AND bot.guid BETWEEN 910000 AND 910071
    AND bot.name = CONCAT(IF(bot.guid < 910036, 'Legionaa', 'Legionhh'),
        CHAR(97 + FLOOR(MOD(bot.guid - 910000, 36) / 26)), CHAR(97 + MOD(MOD(bot.guid - 910000, 36), 26)))
    AND existing.guid IS NULL;

INSERT INTO `characters`
    (`guid`, `account`, `name`, `race`, `class`, `gender`, `level`, `map`,
     `position_x`, `position_y`, `position_z`, `orientation`, `taximask`,
     `online`, `specialization`, `health`, `mana`)
SELECT roster.guid, @legionbot_account, roster.name, roster.race, roster.class_id, 0,
       CASE roster.class_id WHEN 6 THEN 55 WHEN 12 THEN 98 ELSE 1 END,
       roster.map_id, IF(roster.map_id = 0, -8949.95, 1629.36),
       IF(roster.map_id = 0, -132.493, -4373.63), IF(roster.map_id = 0, 83.5312, 31.2),
       0, '', 0, roster.spec, 100, 100
FROM (
    SELECT 910000 + builds.slot + faction.map_id * 36 AS guid,
           CONCAT(IF(faction.map_id = 0, 'Legionav', 'Legionhv'), builds.suffix) AS name,
           IF(faction.map_id = 0, builds.ally_race, builds.horde_race) AS race,
           builds.class_id, builds.spec, faction.map_id
    FROM (
        SELECT 0 AS slot, 'aa' AS suffix, 1 AS class_id, 71 AS spec, 1 AS ally_race, 2 AS horde_race
        UNION ALL SELECT 1, 'ab', 1, 72, 1, 2
        UNION ALL SELECT 2, 'ac', 1, 73, 1, 2
        UNION ALL SELECT 3, 'ad', 2, 65, 1, 10
        UNION ALL SELECT 4, 'ae', 2, 66, 1, 10
        UNION ALL SELECT 5, 'af', 2, 70, 1, 10
        UNION ALL SELECT 6, 'ag', 3, 253, 1, 2
        UNION ALL SELECT 7, 'ah', 3, 254, 1, 2
        UNION ALL SELECT 8, 'ai', 3, 255, 1, 2
        UNION ALL SELECT 9, 'aj', 4, 259, 1, 2
        UNION ALL SELECT 10, 'ak', 4, 260, 1, 2
        UNION ALL SELECT 11, 'al', 4, 261, 1, 2
        UNION ALL SELECT 12, 'am', 5, 256, 1, 5
        UNION ALL SELECT 13, 'an', 5, 257, 1, 5
        UNION ALL SELECT 14, 'ao', 5, 258, 1, 5
        UNION ALL SELECT 15, 'ap', 6, 250, 1, 2
        UNION ALL SELECT 16, 'aq', 6, 251, 1, 2
        UNION ALL SELECT 17, 'ar', 6, 252, 1, 2
        UNION ALL SELECT 18, 'as', 7, 262, 11, 2
        UNION ALL SELECT 19, 'at', 7, 263, 11, 2
        UNION ALL SELECT 20, 'au', 7, 264, 11, 2
        UNION ALL SELECT 21, 'av', 8, 62, 1, 2
        UNION ALL SELECT 22, 'aw', 8, 63, 1, 2
        UNION ALL SELECT 23, 'ax', 8, 64, 1, 2
        UNION ALL SELECT 24, 'ay', 9, 265, 1, 2
        UNION ALL SELECT 25, 'az', 9, 266, 1, 2
        UNION ALL SELECT 26, 'ba', 9, 267, 1, 2
        UNION ALL SELECT 27, 'bb', 10, 268, 1, 2
        UNION ALL SELECT 28, 'bc', 10, 269, 1, 2
        UNION ALL SELECT 29, 'bd', 10, 270, 1, 2
        UNION ALL SELECT 30, 'be', 11, 102, 4, 6
        UNION ALL SELECT 31, 'bf', 11, 103, 4, 6
        UNION ALL SELECT 32, 'bg', 11, 104, 4, 6
        UNION ALL SELECT 33, 'bh', 11, 105, 4, 6
        UNION ALL SELECT 34, 'bi', 12, 577, 4, 10
        UNION ALL SELECT 35, 'bj', 12, 581, 4, 10
    ) AS builds
    CROSS JOIN (SELECT 0 AS map_id UNION ALL SELECT 1) AS faction
) AS roster
WHERE @legionbot_account > 0
  AND EXISTS (SELECT 1 FROM `characters` bot WHERE bot.account = @legionbot_account)
  AND NOT EXISTS (SELECT 1 FROM `characters` c WHERE c.guid = roster.guid OR c.name = roster.name);

INSERT INTO `character_homebind` (`guid`, `mapId`, `zoneId`, `posX`, `posY`, `posZ`)
SELECT c.guid, c.map, IF(c.map = 0, 1519, 1637), c.position_x, c.position_y, c.position_z
FROM `characters` c
WHERE c.account = @legionbot_account
  AND c.guid BETWEEN 910000 AND 910071 AND c.name REGEXP '^Legion(av|hv)[a-b][a-z]$'
  AND NOT EXISTS (SELECT 1 FROM `character_homebind` h WHERE h.guid = c.guid);

-- Dedicated virtual-character PvP templates start with all Legion honor talent rows unlocked.
-- Keep existing earned rank or prestige. Human accounts are outside this seed.
INSERT INTO `character_honor` (`Guid`, `CurrentHonorAtLevel`, `PrestigeLevel`, `HonorLevel`)
SELECT c.guid, 0, 0, 50
FROM `characters` c
WHERE c.account = @legionbot_account AND c.online = 0
  AND ((c.guid BETWEEN 910000 AND 910071 AND c.name REGEXP '^Legion(av|hv)[a-b][a-z]$')
    OR (c.guid, c.name) IN ((900000, 'Bulwark'), (900001, 'Lovley'), (900002, 'Ember'), (900003, 'Faith'),
        (900010, 'Aegis'), (900011, 'Seraphine'), (900012, 'Rook'), (900013, 'Elowen')))
ON DUPLICATE KEY UPDATE `HonorLevel` = IF(
    `character_honor`.`CurrentHonorAtLevel` = 0 AND `character_honor`.`PrestigeLevel` = 0
    AND `character_honor`.`HonorLevel` = 0, 50, `character_honor`.`HonorLevel`);

COMMIT;
