START TRANSACTION;

-- Spirit Realm 88981 adds the native phase 395, not a server phase-mask bit.
UPDATE `creature` SET phaseMask = 1, PhaseId = '395'
WHERE map = 0 AND areaId = 5139 AND phaseMask = 2 AND PhaseId = ''
  AND ((guid = 260981 AND id = 47838) OR (guid = 260982 AND id = 47839) OR (guid = 260983 AND id = 47840));

UPDATE `creature_template` SET AIName = '', ScriptName = 'npc_gullet_spirit_shrine'
WHERE entry IN (47838, 47839, 47840) AND AIName = 'SmartAI' AND ScriptName = '';

DELETE s FROM `smart_scripts` s
JOIN `creature_template` t ON t.entry = s.entryorguid AND t.ScriptName = 'npc_gullet_spirit_shrine'
WHERE s.entryorguid IN (47838, 47839, 47840) AND s.source_type = 0
  AND ((s.id = 0 AND s.link = 1 AND s.event_type = 4 AND s.action_type = 33 AND s.action_param1 = s.entryorguid AND s.target_type = 18)
    OR (s.id = 1 AND s.link = 2 AND s.event_type = 61 AND s.action_type = 11 AND s.action_param1 = 99634)
    OR (s.id = 2 AND s.link = 0 AND s.event_type = 61 AND s.action_type = 24));

-- Use the existing Uchek option and its native 88981 SmartAI action.
INSERT INTO `gossip_menu` (MenuID, TextID)
SELECT 47826, 68 FROM `npc_text` t WHERE t.ID = 68
  AND NOT EXISTS (SELECT 1 FROM `gossip_menu` g WHERE g.MenuID = 47826);

-- The Gullet spirit positions are recorded in the later local TrinityCore archive.
UPDATE `creature_template` SET minlevel = 84, maxlevel = 84
WHERE entry IN (47823, 47824) AND minlevel = 1 AND maxlevel = 1 AND faction = 1925;

INSERT INTO `creature` (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, spawntimesecs, spawndist, MovementType)
SELECT p.guid, p.entry, 0, 4922, 5139, 1, 1, '395', p.x, p.y, p.z, p.yaw, 120, 10, 1
FROM (
    SELECT 540900 AS guid, 47824 AS entry, -3399.52 AS x, -4226.56 AS y, 206.085 AS z, 3.60291 AS yaw
    UNION ALL
    SELECT 540901, 47824, -3478.41, -4272.82, 207.065, 4.66025
    UNION ALL
    SELECT 540902, 47823, -3508.52, -4272.54, 204.913, 1.74533
    UNION ALL
    SELECT 540903, 47823, -3498.68, -4262.3, 203.965, 3.75246
    UNION ALL
    SELECT 540904, 47824, -3532.58, -4284.96, 206.01, 2.5687
    UNION ALL
    SELECT 540905, 47824, -3450.78, -4252.84, 213.058, 5.26467
    UNION ALL
    SELECT 540906, 47824, -3399.58, -4208.77, 207.449, 1.86022
    UNION ALL
    SELECT 540907, 47824, -3369.25, -4263.16, 220.244, 0.13733
    UNION ALL
    SELECT 540908, 47824, -3393.56, -4264.32, 203.8, 3.73503
    UNION ALL
    SELECT 540909, 47823, -3515.28, -4249.48, 213.74, 1.27409
    UNION ALL
    SELECT 540910, 47823, -3437.89, -4205.96, 212.434, 4.82527
    UNION ALL
    SELECT 540911, 47823, -3362.68, -4255.09, 220.764, 1.82926
    UNION ALL
    SELECT 540912, 47824, -3443.04, -4222.89, 212.521, 2.27696
    UNION ALL
    SELECT 540913, 47824, -3516.28, -4236.91, 212.928, 3.21141
    UNION ALL
    SELECT 540914, 47824, -3401.03, -4284.56, 211.956, 2.85666
    UNION ALL
    SELECT 540915, 47823, -3529.15, -4243.45, 209.983, 5.78803
    UNION ALL
    SELECT 540916, 47823, -3383.48, -4279.73, 216.955, 0.616659
) p
JOIN `creature_template` t ON t.entry = p.entry AND t.faction = 1925
WHERE NOT EXISTS (SELECT 1 FROM `creature` c WHERE c.guid = p.guid
    OR (c.id = p.entry AND c.map = 0 AND ABS(c.position_x - p.x) < 0.1
       AND ABS(c.position_y - p.y) < 0.1 AND ABS(c.position_z - p.z) < 0.1));

INSERT INTO `spell_script_names` (spell_id, ScriptName)
SELECT 88983, 'spell_gullet_purifying_light'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` s WHERE s.spell_id = 88983 AND s.ScriptName = 'spell_gullet_purifying_light');

COMMIT;
