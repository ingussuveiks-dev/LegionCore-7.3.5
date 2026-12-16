-- LegionCore bonus objective variant. The stock cache template and placements are unavailable.
START TRANSACTION;

INSERT IGNORE INTO gameobject_template
    (entry, type, displayId, name, Size, Data3, Data5, Data16, VerifiedBuild)
VALUES (234433, 10, 10314, 'Recovered Harbor Supplies', 1, 1500, 1, 1, 0);

INSERT IGNORE INTO quest_objectives
    (ID, QuestID, Type, StorageIndex, ObjectID, Amount, Flags, Flags2, TaskStep, Description, VerifiedBuild)
VALUES
    (274655, 36338, 2, 6, 234433, 20, 92, 0, 5, 'Caches', 25549),
    (275221, 36808, 2, 6, 234433, 20, 92, 0, 5, 'Caches', 25549),
    (276652, 37635, 2, 6, 234433, 20, 92, 0, 5, 'Caches', 25549),
    (276665, 37636, 2, 6, 234433, 20, 92, 0, 5, 'Caches', 25549);

INSERT IGNORE INTO gameobject
    (guid, id, map, zoneId, areaId, PhaseId, position_x, position_y, position_z, orientation,
     rotation2, rotation3, spawntimesecs, animprogress, state)
VALUES
    (25312700, 234433, 1116, 6662, 7418, '', 3669.28, 3562.66, 1.98, 0, 0, 1, 90, 255, 1),
    (25312701, 234433, 1116, 6662, 7420, '', 3316.72, 3182.06, 20.18, 0, 0, 1, 90, 255, 1),
    (25312702, 234433, 1116, 6662, 7420, '', 3421.76, 3014.31, 24.94, 0, 0, 1, 90, 255, 1),
    (25312703, 234433, 1116, 6662, 7420, '', 3195.37, 3000.4, 23.08, 0, 0, 1, 90, 255, 1);

COMMIT;
