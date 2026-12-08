-- Original quest actors at the Magnarok objective pins and the Ascent turn-in.
INSERT IGNORE INTO `creature`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `PhaseId`,
     `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`)
VALUES
    (25394000, 74253, 1116, 6720, 6782, 1, 1, '', 7066, 2982, 178.955, 4.65, 300),
    (25394001, 74589, 1116, 6720, 6784, 1, 1, '', 7312.81, 3177.13, 143.956, 1.53, 300),
    (25394002, 74591, 1116, 6720, 6784, 1, 1, '', 7157.88, 3226.04, 147.428, 0.62, 300);

UPDATE `creature_template` SET `ScriptName`='npc_frostfire_fury_child'
WHERE `entry` IN (74589,74591) AND `ScriptName`='' AND `AIName`='';

-- Keep spell 150305 and request the client package from the actual clicked child.
INSERT IGNORE INTO `spell_scene` (`SceneScriptPackageID`, `MiscValue`, `PlaybackFlags`, `CustomDuration`, `ScriptName`, `comment`)
VALUES (605, 306, 16, 0, 'scene_frostfire_fury_rescue', 'Frostfire Ridge - Capturing a Fury');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (18, 74589, 150305, 0, 0, 9, 0, 32983, 0, 0, 0, 0, '', 'Flamrog - active rescue'),
    (18, 74589, 150305, 0, 0, 2, 0, 101774, 1, 0, 0, 0, '', 'Flamrog - carried fire totem'),
    (18, 74589, 150305, 0, 0, 41, 0, 32983, 74589, 1, 1, 0, '', 'Flamrog - pending rescue objective'),
    (18, 74591, 150305, 0, 0, 9, 0, 32983, 0, 0, 0, 0, '', 'Kindler - active rescue'),
    (18, 74591, 150305, 0, 0, 2, 0, 101774, 1, 0, 0, 0, '', 'Kindler - carried fire totem'),
    (18, 74591, 150305, 0, 0, 41, 0, 32983, 74591, 1, 1, 0, '', 'Kindler - pending rescue objective'),
    (18, 74589, 150305, 0, 0, 35, 0, 1, 5, 4, 0, 0, '', 'Flamrog - nearby clicker'),
    (18, 74591, 150305, 0, 0, 35, 0, 1, 5, 4, 0, 0, '', 'Kindler - nearby clicker'),
    (19, 0, 32984, 0, 0, 8, 0, 33444, 0, 0, 0, 0, '', 'The Ascent - require rewarded Eatercology alongside In the Shadow of Giants');
