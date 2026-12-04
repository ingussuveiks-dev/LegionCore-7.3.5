START TRANSACTION;

-- Restore the historical Doom's Vigil podium and keep its native type-22 cast.
SET @GraduationPodiumExists := EXISTS (SELECT 1 FROM `gameobject` WHERE `id` = 202996 AND `map` = 1 AND `areaId` = 4996);
INSERT INTO `gameobject`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`,
     `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
SELECT 180448, 202996, 1, 616, 4996, 1, 1, 4742.51, -4971.33, 907.419, 4.71239, 0, 0, -0.707107, 0.707107, 300, 255, 1
WHERE @GraduationPodiumExists = 0
ON DUPLICATE KEY UPDATE `guid` = `guid`;

UPDATE `gameobject_template`
SET `ScriptName` = 'go_q25315_initiation_podium'
WHERE `entry` = 202996 AND `type` = 22 AND `Data0` = 74948 AND `AIName` = '' AND `ScriptName` = '';

-- Effect 252 uses TARGET_DEST_DB. Put the speaker behind the restored podium facing the audience.
INSERT INTO `spell_target_position`
    (`id`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (74948, 1, 4742.51, -4972.55, 907.49, 1.5708)
ON DUPLICATE KEY UPDATE `id` = `id`;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (74948, 'spell_q25315_podium_cast'),
    (74934, 'spell_q25315_podium_answer'),
    (74935, 'spell_q25315_podium_answer'),
    (74937, 'spell_q25315_podium_answer');

-- Positions from the local 5.4.8 Doom's Vigil spawns. The script publishes them only for the speaker.
INSERT IGNORE INTO `creature_summon_groups`
    (`summonerId`, `id`, `summonerType`, `groupId`, `entry`, `position_x`, `position_y`, `position_z`,
     `orientation`, `summonType`, `summonTime`)
VALUES
    (202996, 299281, 1, 0, 40185, 4748.17, -4967.89, 907.017, 4.20624, 3, 240000),
    (202996, 299282, 1, 0, 40185, 4732.29, -4962.55, 907.641, 5.3058, 3, 240000),
    (202996, 299283, 1, 0, 40185, 4747.47, -4965.51, 907.03, 4.34587, 3, 240000),
    (202996, 299284, 1, 0, 40185, 4743.4, -4965.45, 907.339, 4.66003, 3, 240000),
    (202996, 299285, 1, 0, 40185, 4744.98, -4965.96, 907.266, 4.5204, 3, 240000),
    (202996, 299286, 1, 0, 40185, 4744.25, -4967.61, 907.331, 4.55531, 3, 240000),
    (202996, 299287, 1, 0, 40185, 4753.42, -4960.69, 906.364, 3.94444, 3, 240000),
    (202996, 299288, 1, 0, 40185, 4735.46, -4962.81, 907.517, 5.16617, 3, 240000),
    (202996, 299289, 1, 0, 40185, 4747.83, -4960.98, 906.815, 4.66003, 3, 240000),
    (202996, 299290, 1, 0, 40185, 4745.94, -4967.39, 907.238, 4.41568, 3, 240000),
    (202996, 299277, 1, 1, 39749, 4709.96, -4969.65, 906.74, 0.663225, 3, 15000),
    (202996, 299278, 1, 1, 39749, 4747.78, -4972.48, 907.225, 2.05949, 3, 15000),
    (202996, 299279, 1, 1, 39749, 4770.69, -4977.75, 906.307, 2.51327, 3, 15000),
    (202996, 299280, 1, 1, 39749, 4736.8, -4971.97, 907.61, 1.23918, 3, 15000);

COMMIT;
