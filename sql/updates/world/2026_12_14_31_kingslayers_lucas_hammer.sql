-- Lucas throws the hammer from the end of his route toward the center of the bridge.
INSERT IGNORE INTO `spell_target_position`
    (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (215382, 1620, -8535.76, 451.816, 105.9, 0);

-- The existing Revealing Light volume casts the native stealth-removing hit on hostile rogues entering it.
INSERT IGNORE INTO `areatrigger_actions`
    (`entry`, `customEntry`, `id`, `moment`, `actionType`, `targetFlags`, `spellId`, `hasAura`, `comment`)
SELECT `entry`, `customEntry`, 0, 1, 0, 4104, 215385, 1784, 'Kingslayers - Revealing Light exposes a stealthed player'
FROM `areatrigger_template` WHERE `entry` = 7369 AND `spellId` = 215386 AND `customEntry` = 11817;
