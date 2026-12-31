START TRANSACTION;

-- Keep objective quantities and register the same items with native quest abandonment.
UPDATE `quest_template` q
JOIN (
    SELECT 26784 AS QuestID, 60333 AS ItemID, 5 AS Quantity
    UNION ALL SELECT 27302, 60982, 10
    UNION ALL SELECT 27303, 60981, 5
    UNION ALL SELECT 27433, 61048, 5
    UNION ALL SELECT 27537, 60333, 5
    UNION ALL SELECT 28090, 62926, 1
    UNION ALL SELECT 28104, 62926, 1
    UNION ALL SELECT 28593, 64584, 1
) route ON route.QuestID = q.ID
JOIN `quest_objectives` o ON o.QuestID = q.ID AND o.Type = 1 AND o.ObjectID = route.ItemID AND o.Amount = route.Quantity
SET q.ItemDrop1 = route.ItemID, q.ItemDropQuantity1 = route.Quantity
WHERE q.StartItem = 0 AND q.ItemDrop1 = 0 AND q.ItemDropQuantity1 = 0
  AND q.ItemDrop2 = 0 AND q.ItemDrop3 = 0 AND q.ItemDrop4 = 0;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.QuestID = q.ID AND o.Type = 1 AND o.ObjectID = 62927 AND o.Amount = 1
SET q.ItemDrop2 = 62927, q.ItemDropQuantity2 = 1
WHERE q.ID IN (28090, 28104) AND q.StartItem = 0 AND q.ItemDrop1 = 62926 AND q.ItemDropQuantity1 = 1
  AND q.ItemDrop2 = 0 AND q.ItemDropQuantity2 = 0 AND q.ItemDrop3 = 0 AND q.ItemDrop4 = 0;

-- Use the 7.3.5 opening lock and consumable behavior for the same barrel entry.
UPDATE `gameobject_template` SET Data0 = 1691, Data3 = 1
WHERE entry = 205422 AND type = 3 AND Data0 = 1818 AND Data1 = 205422 AND Data2 = 0 AND Data3 = 0 AND ScriptName = '';

-- These placements use matching later TrinityCore map-0 coordinates in Drakgor.
INSERT INTO `gameobject` (guid, id, map, zoneId, areaId, spawnMask, phaseMask, position_x, position_y, position_z,
    orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT p.guid, 205422, 0, 4922, 5439, 1, 1, p.x, p.y, p.z, p.yaw, p.q0, p.q1, p.q2, p.q3, 120, 255, 1
FROM (
    SELECT 348980 AS guid, -2681.86 AS x, -4782.81 AS y, 174.997 AS z, 2.1293 AS yaw, 0 AS q0, 0 AS q1, 0.874619 AS q2, 0.48481 AS q3
    UNION ALL
    SELECT 348981, -2725.67, -4863.45, 184.432, 1.15192, 0, 0, 0.544639, 0.838671
    UNION ALL
    SELECT 348982, -2676.98, -4725.56, 175.005, 3.54302, 0, 0, -0.979924, 0.19937
    UNION ALL
    SELECT 348983, -2673.36, -4628.92, 183.864, 4.43314, 0, 0, -0.798635, 0.601815
    UNION ALL
    SELECT 348984, -2689.44, -4674.13, 183.97, 3.75246, 0, 0, -0.953716, 0.300708
    UNION ALL
    SELECT 348985, -2679.03, -4670.53, 184.672, 1.67551, 0, 0, 0.743144, 0.669132
    UNION ALL
    SELECT 348986, -2678.76, -4656.24, 184.931, 2.65289, 0, 0, 0.970295, 0.241925
    UNION ALL
    SELECT 348987, -2714.19, -4645.74, 183.088, 3.14159, 0, 0, -1, 0
    UNION ALL
    SELECT 348988, -2741.86, -4674.59, 191.682, 2.28638, 0, 0, 0.909961, 0.414694
    UNION ALL
    SELECT 348989, -2754.9, -4597.76, 185.847, 4.38078, 0, 0, -0.814116, 0.580703
    UNION ALL
    SELECT 348990, -2790.53, -4581.57, 185.596, 6.26573, 0, 0, -0.00872612, 0.999962
    UNION ALL
    SELECT 348991, -2807.67, -4620.81, 187.043, 0.541051, 0, 0, 0.267238, 0.963631
    UNION ALL
    SELECT 348992, -2792.09, -4616.36, 186.381, 2.32129, 0, 0, 0.91706, 0.39875
    UNION ALL
    SELECT 348993, -2822.75, -4647.32, 195.114, 4.92183, 0, 0, -0.62932, 0.777146
    UNION ALL
    SELECT 348994, -2803.53, -4687.26, 191.437, 6.12611, 0, 0, -0.0784588, 0.996917
    UNION ALL
    SELECT 348995, -2781.19, -4730.31, 191.485, 2.53072, 0, 0, 0.953716, 0.300708
    UNION ALL
    SELECT 348996, -2780.97, -4729.16, 191.485, 2.60053, 0, 0, 0.96363, 0.267241
    UNION ALL
    SELECT 348997, -2746.31, -4741.4, 191.485, 6.16101, 0, 0, -0.0610485, 0.998135
    UNION ALL
    SELECT 348998, -2787.52, -4751.83, 192.372, 0.139625, 0, 0, 0.0697555, 0.997564
    UNION ALL
    SELECT 348999, -2791.58, -4785.73, 192.375, 1.37881, 0, 0, 0.636078, 0.771625
) p
JOIN `gameobject_template` g ON g.entry = 205422 AND g.type = 3 AND g.Data0 = 1691 AND g.Data1 = 205422
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.guid = p.guid)
  AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.id = 205422 AND existing.map = 0
      AND ABS(existing.position_x - p.x) < 0.1 AND ABS(existing.position_y - p.y) < 0.1 AND ABS(existing.position_z - p.z) < 0.1);

-- The matching 7.3.5 tables give one oil or samophlange from the placed source.
UPDATE `gameobject_loot_template` l
JOIN `gameobject_template` g ON g.type = 3 AND g.Data1 = l.Entry
SET l.Chance = 100
WHERE l.Currency = 0 AND l.Reference = 0 AND l.QuestRequired = 1 AND l.LootMode = 1
  AND l.GroupId = 0 AND l.MinCount = 1 AND l.MaxCount = 1
  AND ((g.entry = 205422 AND l.Entry = 205422 AND l.Item = 60982 AND ABS(l.Chance - 99.6405) < 0.00005)
    OR (g.entry = 207259 AND l.Entry = 36086 AND l.Item = 64584 AND ABS(l.Chance - 39.0) < 0.00005));

COMMIT;
