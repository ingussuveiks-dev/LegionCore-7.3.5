-- Four existing Blackfuse Company templates guard the submerged shipment in Nagrand.
UPDATE `creature_template` SET `minlevel`=100, `maxlevel`=100, `faction`=16, `AIName`='SmartAI'
WHERE `entry` IN (95095, 95097, 95098, 95100) AND `minlevel`=1 AND `maxlevel`=1 AND `faction`=35 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (25393993, 95095, 1116, 6755, 7255, 1, 1, '', 4877.52, 5937.38, -117.600, 0.57, 300),
    (25393994, 95097, 1116, 6755, 7255, 1, 1, '', 4885.08, 5926.03, -118.709, 1.94, 300),
    (25393995, 95098, 1116, 6755, 7255, 1, 1, '', 4862.38, 5937.38, -115.596, 0.09, 300),
    (25393996, 95100, 1116, 6755, 7255, 1, 1, '', 4877.52, 5914.68, -123.628, 1.47, 300);

-- Vulf and Dollos assist each other while guarding their own positions.
INSERT IGNORE INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`)
VALUES (25393994, 25393994, 0, 0, 3), (25393994, 25393996, 0, 0, 3);

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`,
     `action_type`, `action_param1`, `target_type`, `comment`)
VALUES
    (95095, 0, 0, 0, 0, 3500, 4500, 20000, 24000, 11, 188713, 1, 'Ghains - In Combat - Cast Blackfuse Bodyguard'),
    (95097, 0, 0, 0, 0, 5000, 6500, 14000, 18000, 11, 188732, 2, 'Vulf - In Combat - Cast Reckless Rockets'),
    (95097, 0, 1, 0, 0, 2000, 3000, 3500, 4500, 11, 188734, 2, 'Vulf - In Combat - Shoot'),
    (95098, 0, 0, 0, 0, 3500, 5000, 16000, 21000, 11, 188747, 1, 'Huxto - In Combat - Cast Mad Bombs'),
    (95100, 0, 0, 0, 0, 5000, 6500, 14000, 18000, 11, 188773, 2, 'Dollos - In Combat - Launch Sunken Lob-omb'),
    (95100, 0, 1, 0, 0, 2000, 3000, 3500, 4500, 11, 188734, 2, 'Dollos - In Combat - Shoot');

-- Keep the shield bound to the channel and fire the rocket's native impact once.
INSERT IGNORE INTO `areatrigger_template` (`entry`, `spellId`, `customEntry`, `Radius`, `HasAttached`, `isMoving`, `Speed`, `comment`)
VALUES
    (4513, 188713, 0, 10, 1, 0, 0, 'Blackfuse Bodyguard'),
    (4517, 188773, 0, 1.5, 0, 1, 12, 'Sunken Lob-omb');

INSERT IGNORE INTO `areatrigger_data` (`entry`, `spellId`, `customEntry`, `moveType`)
VALUES (4517, 188773, 0, 12);

INSERT IGNORE INTO `areatrigger_actions` (`entry`, `customEntry`, `id`, `moment`, `actionType`, `targetFlags`, `spellId`, `maxCharges`, `comment`)
VALUES
    (4513, 0, 0, 1, 0, 1, 188716, 0, 'Bodyguard - Protect friendly units on entry'),
    (4513, 0, 1, 34, 13, 1, 188716, 0, 'Bodyguard - Remove this channel protection on exit or removal'),
    (4517, 0, 0, 1, 0, 2, 188777, 1, 'Sunken Lob-omb - On enemy contact, deal damage and knock back');
