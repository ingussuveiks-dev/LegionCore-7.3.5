-- The first cleansing totem follows the delivery of the gathered materials.
UPDATE quest_template_addon
SET PrevQuestID = 20440
WHERE ID = 24440 AND PrevQuestID = 0;

-- Wildmane's native spell focus has no event or pool that publishes it.
UPDATE gameobject
SET spawntimesecs = 120
WHERE guid = 139488 AND id = 2909 AND map = 1 AND zoneId = 215 AND areaId = 398 AND spawntimesecs = -1;

-- Activate the placed well-cleansing auras through the original spell events.
UPDATE gameobject
SET spawntimesecs = -120
WHERE id = 2904 AND map = 1 AND zoneId = 215 AND spawntimesecs = 120
  AND ((guid = 32672 AND areaId = 396) OR (guid = 32923 AND areaId = 397));

UPDATE event_scripts
SET datalong = CASE id WHEN 466 THEN 32672 WHEN 467 THEN 32923 END
WHERE delay = 0 AND command = 9 AND datalong2 = 0 AND dataint = 0 AND x = 0 AND y = 0 AND z = 0 AND o = 0
  AND ((id = 466 AND datalong = 46424) OR (id = 467 AND datalong = 46425));

-- Reuse the native aura at the Wildmane pump for the third original ritual event.
INSERT INTO gameobject
  (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId, position_x, position_y, position_z, orientation,
   rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, AiID, state, isActive, personal_size)
SELECT 139489, 2904, focus.map, focus.zoneId, focus.areaId, focus.spawnMask, focus.phaseMask, focus.PhaseId,
       focus.position_x, focus.position_y, focus.position_z + 0.45, focus.orientation,
       focus.rotation0, focus.rotation1, focus.rotation2, focus.rotation3, -120, 255, 0, 1, 0, 0
FROM gameobject AS focus
WHERE focus.guid = 139488 AND focus.id = 2909 AND focus.map = 1 AND focus.zoneId = 215 AND focus.areaId = 398
ON DUPLICATE KEY UPDATE guid = gameobject.guid;

INSERT INTO event_scripts (id, delay, command, datalong, datalong2, dataint, x, y, z, o)
SELECT 468, 0, 9, 139489, 0, 0, 0, 0, 0, 0
WHERE EXISTS (SELECT 1 FROM gameobject WHERE guid = 139489 AND id = 2904 AND map = 1 AND zoneId = 215 AND areaId = 398)
  AND NOT EXISTS (SELECT 1 FROM event_scripts WHERE id = 468);
