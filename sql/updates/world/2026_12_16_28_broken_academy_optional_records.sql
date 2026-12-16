-- LegionCore bonus objective variant. The original object identity and placements are unavailable.
START TRANSACTION;

INSERT IGNORE INTO gameobject_template
    (entry, type, displayId, name, Size, Data1, Data3, Data5, Data16, VerifiedBuild)
VALUES (240566, 10, 34677, 'Recovered Academy Records', 1, 37466, 1500, 1, 1, 0);

INSERT IGNORE INTO quest_objectives
    (ID, QuestID, Type, StorageIndex, ObjectID, Amount, Flags, Flags2, TaskStep, Description, VerifiedBuild)
VALUES (277677, 37466, 2, 5, 240566, 17, 92, 0, 6, '', 25549);

INSERT IGNORE INTO gameobject
    (guid, id, map, zoneId, areaId, PhaseId, position_x, position_y, position_z, orientation,
     rotation2, rotation3, spawntimesecs, animprogress, state)
VALUES
    (25312710, 240566, 1220, 7334, 7366, '', -250.88, 6246.41, 56.14, 0, 0, 1, 90, 255, 1),
    (25312711, 240566, 1220, 7334, 7366, '', -244.274, 6133.85, 45.43, 0, 0, 1, 90, 255, 1),
    (25312712, 240566, 1220, 7334, 7366, '', -44.6632, 6118.25, 25.78, 0, 0, 1, 90, 255, 1),
    (25312713, 240566, 1220, 7334, 7366, '', -78.658, 6200.85, 2.25, 0, 0, 1, 90, 255, 1);

COMMIT;
