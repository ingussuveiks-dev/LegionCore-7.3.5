-- Kvaldir Spoils starts blocked by the initial IN_USE flag.
UPDATE `gameobject_template`
SET `flags` = `flags` & ~1
WHERE `entry` = 244565 AND `type` = 10 AND `Data0` = 1691 AND `Data1` = 38343 AND `Data10` = 192433;
