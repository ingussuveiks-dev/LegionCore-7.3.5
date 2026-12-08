-- Frostwall's existing Storehouse crates were detached from their quest loot.
UPDATE `gameobject_template`
SET `Data1` = 237257, `questItem1` = 118417
WHERE `entry` = 237257 AND `type` = 3 AND `displayId` = 17115 AND `Data8` = 37060
  AND `Data1` IN (0, 237257) AND `questItem1` IN (0, 118417);
