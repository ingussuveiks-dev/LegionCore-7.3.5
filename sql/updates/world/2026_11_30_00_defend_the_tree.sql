-- Defend the Tree! (13935). Reconnect the original option and the two native
-- spell effects. Vehicle 227 supplies a checked, steerable single-driver seat.
-- The three Warsong formations use the archived Cataclysm spawn coordinates.
START TRANSACTION;

SET @shadumbra_old := (
    EXISTS (SELECT 1 FROM creature_template WHERE entry=34377 AND gossip_menu_id=0 AND AIName='' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=3831 AND VehicleId=0 AND AIName='' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature WHERE guid=112277 AND id=34377 AND map=1)
    AND EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID=10506 AND OptionID=0 AND OptionBroadcastTextID=34586 AND ActionMenuID=0)
    AND (SELECT COUNT(*) FROM creature_template WHERE entry IN(32850,32856,34390) AND faction=35)=3
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id IN(32850,32856,34390) OR guid BETWEEN 146981170 AND 146981203)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10506 AND SourceEntry=0)
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id IN(61872,65465))
    AND NOT EXISTS (SELECT 1 FROM spell_target_position WHERE id=65405)
    AND NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID=3831 AND GroupID IN(0,1))
);

UPDATE creature_template
SET gossip_menu_id=10506, ScriptName='npc_ashenvale_halannia'
WHERE @shadumbra_old AND entry=34377;

UPDATE creature_template
SET VehicleId=227, ScriptName='npc_ashenvale_shadumbra'
WHERE @shadumbra_old AND entry=3831;

UPDATE creature_template SET faction=1801
WHERE @shadumbra_old AND entry IN(32850,32856,34390);

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 15,10506,0,0,9,0,13935,'Halannia: invoke Shadumbra during Defend the Tree'
WHERE @shadumbra_old;

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 61872,'spell_ashenvale_invoke_shadumbra' WHERE @shadumbra_old
UNION ALL
SELECT 65465,'spell_ashenvale_exit_shadumbra' WHERE @shadumbra_old;

INSERT INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 65405, map, position_x, position_y, position_z, orientation
FROM creature WHERE @shadumbra_old AND guid=112277 AND id=34377 AND map=1;

INSERT INTO creature_text
    (CreatureID, GroupID, ID, Text, Type, Language, Probability, Emote, Duration, Sound, BroadcastTextID, comment)
SELECT 3831,0,0,'',42,0,100,0,0,0,34587,'Shadumbra: announce the attack to its driver' WHERE @shadumbra_old
UNION ALL
SELECT 3831,1,0,'',42,0,100,0,0,0,34588,'Shadumbra: warn its driver to return' WHERE @shadumbra_old;

-- Group visibility uses the native aura's server phase mask 2 and phase 170.
-- A minute lets the original groups repopulate for the required 50 deaths.
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT guid,id,mapId,zoneId,areaId,spawnMask,phaseMask,phaseId,x,y,z,o,respawn
FROM (
    SELECT 146981170 AS guid, 32856 AS id, 1 AS mapId, 331 AS zoneId, 426 AS areaId, 1 AS spawnMask, 2 AS phaseMask, '170' AS phaseId, 2654.01 AS x, -1781.57 AS y, 191.04 AS z, 5.30359 AS o, 60 AS respawn
    UNION ALL SELECT 146981171, 32856, 1, 331, 426, 1, 2, '170', 2643.57, -1767.58, 186.661, 0.430191, 60
    UNION ALL SELECT 146981172, 32856, 1, 331, 426, 1, 2, '170', 2722.39, -1795.86, 205.988, 5.0774, 60
    UNION ALL SELECT 146981173, 32856, 1, 331, 426, 1, 2, '170', 2709.83, -1796.86, 204.598, 5.43082, 60
    UNION ALL SELECT 146981174, 32856, 1, 331, 426, 1, 2, '170', 2700.08, -1797.2, 199.978, 5.05854, 60
    UNION ALL SELECT 146981175, 32856, 1, 331, 426, 1, 2, '170', 2679.35, -1801.87, 194.429, 5.52036, 60
    UNION ALL SELECT 146981176, 32856, 1, 331, 426, 1, 2, '170', 2633.14, -1810.46, 185.83, 2.4683, 60
    UNION ALL SELECT 146981177, 32856, 1, 331, 426, 1, 2, '170', 2633.28, -1797.69, 186.795, 1.59258, 60
    UNION ALL SELECT 146981178, 32856, 1, 331, 426, 1, 2, '170', 2629.82, -1781.8, 185.314, 1.85962, 60
    UNION ALL SELECT 146981179, 32856, 1, 331, 426, 1, 2, '170', 2663.25, -1795.09, 191.063, 5.31144, 60
    UNION ALL SELECT 146981180, 34390, 1, 331, 426, 1, 2, '170', 2610.43, -1843.24, 170.162, 0.365003, 60
    UNION ALL SELECT 146981181, 34390, 1, 331, 426, 1, 2, '170', 2736.65, -1921.71, 181.188, 1.92324, 60
    UNION ALL SELECT 146981182, 34390, 1, 331, 426, 1, 2, '170', 2716.88, -1916.91, 190.896, 5.13159, 60
    UNION ALL SELECT 146981183, 34390, 1, 331, 426, 1, 2, '170', 2682.94, -1892.02, 190.01, 5.57141, 60
    UNION ALL SELECT 146981184, 34390, 1, 331, 426, 1, 2, '170', 2660.4, -1874.31, 190.368, 0.269976, 60
    UNION ALL SELECT 146981185, 34390, 1, 331, 426, 1, 2, '170', 2649.86, -1865.45, 188.478, 6.239, 60
    UNION ALL SELECT 146981186, 34390, 1, 331, 426, 1, 2, '170', 2654, -1851.73, 187.355, 5.63817, 60
    UNION ALL SELECT 146981187, 34390, 1, 331, 426, 1, 2, '170', 2651.91, -1841.01, 184.92, 0.262904, 60
    UNION ALL SELECT 146981188, 34390, 1, 331, 426, 1, 2, '170', 2637.88, -1844.79, 184.304, 0.262904, 60
    UNION ALL SELECT 146981189, 34390, 1, 331, 426, 1, 2, '170', 2640.03, -1857.3, 186.114, 0.0390658, 60
    UNION ALL SELECT 146981190, 34390, 1, 331, 426, 1, 2, '170', 2623.52, -1857.94, 181.894, 0.0390658, 60
    UNION ALL SELECT 146981191, 32850, 1, 331, 2457, 1, 2, '170', 2707.13, -1972.46, 159.632, 1.51876, 60
    UNION ALL SELECT 146981192, 32850, 1, 331, 2457, 1, 2, '170', 2724.38, -1972.21, 161.139, 1.51876, 60
    UNION ALL SELECT 146981193, 32850, 1, 331, 426, 1, 2, '170', 2758.52, -1952.06, 166.47, 2.11174, 60
    UNION ALL SELECT 146981194, 32850, 1, 331, 2457, 1, 2, '170', 2551.53, -1860.61, 147.731, 0.15609, 60
    UNION ALL SELECT 146981195, 32850, 1, 331, 2457, 1, 2, '170', 2580.1, -1887.98, 151.364, 0.62733, 60
    UNION ALL SELECT 146981196, 32850, 1, 331, 2457, 1, 2, '170', 2638.4, -1948.45, 156.346, 0.980761, 60
    UNION ALL SELECT 146981197, 32850, 1, 331, 2457, 1, 2, '170', 2623.8, -1932.79, 155.519, 0.615551, 60
    UNION ALL SELECT 146981198, 32850, 1, 331, 2457, 1, 2, '170', 2663.22, -1970.77, 157.861, 0.988616, 60
    UNION ALL SELECT 146981199, 32850, 1, 331, 2457, 1, 2, '170', 2650.94, -1954.32, 158.544, 0.701946, 60
    UNION ALL SELECT 146981200, 32850, 1, 331, 2457, 1, 2, '170', 2678.39, -1969.46, 159.659, 1.17711, 60
    UNION ALL SELECT 146981201, 32850, 1, 331, 2457, 1, 2, '170', 2597.73, -1907.8, 153.51, 0.717651, 60
    UNION ALL SELECT 146981202, 32850, 1, 331, 2457, 1, 2, '170', 2609.23, -1920.55, 154.133, 0.792264, 60
    UNION ALL SELECT 146981203, 32850, 1, 331, 2457, 1, 2, '170', 2694.15, -1970.53, 160.495, 1.452, 60
) AS warsong
WHERE @shadumbra_old;

COMMIT;
