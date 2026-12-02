-- The original world Riders and their quest objective entries have distinct IDs.
START TRANSACTION;

UPDATE `creature_template_wdb`
SET `KillCredit1` = CASE `Entry` WHEN 30953 THEN 31159 WHEN 30954 THEN 31160 WHEN 30956 THEN 31161 END
WHERE `Entry` IN (30953, 30954, 30956) AND `KillCredit1` = 0 AND `KillCredit2` = 0;

-- Activate the existing Rider combat schedules.
UPDATE `creature_template` SET `AIName` = 'SmartAI'
WHERE `entry` IN (30953, 30954, 30956) AND `AIName` = '' AND `ScriptName` = '';

COMMIT;
