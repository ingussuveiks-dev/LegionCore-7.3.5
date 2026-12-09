-- Gazlowe can resume Build Your Barracks at the player's upgraded Frostwall.
INSERT INTO `instance_template` (`map`, `parent`, `script`, `allowMount`, `bonusChance`)
SELECT 1330, 1116, 'wod_garrisone_horde_lvl2', 1, 0
WHERE NOT EXISTS (SELECT 1 FROM `instance_template` WHERE `map` = 1330);
INSERT INTO `instance_template` (`map`, `parent`, `script`, `allowMount`, `bonusChance`)
SELECT 1153, 1116, 'wod_garrisone_horde_lvl3', 1, 0
WHERE NOT EXISTS (SELECT 1 FROM `instance_template` WHERE `map` = 1153);

UPDATE `instance_template` SET `script` = 'wod_garrisone_horde_lvl2' WHERE `map` = 1330 AND `script` = '';
UPDATE `instance_template` SET `script` = 'wod_garrisone_horde_lvl3' WHERE `map` = 1153 AND `script` = '';
