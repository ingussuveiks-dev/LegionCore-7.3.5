START TRANSACTION;

-- Limit interaction with the shared glider template to the Broken Precipice spawn.
UPDATE gameobject_template SET ScriptName = 'go_wod_greblin_glider'
WHERE entry = 232568 AND type = 5 AND ScriptName = '';

UPDATE creature_template SET ScriptName = 'npc_wod_greblin_actors'
WHERE entry IN (83686, 83734) AND AIName = '' AND ScriptName = '';

UPDATE creature_template SET ScriptName = 'npc_wod_greblin_fall'
WHERE entry = 83695 AND AIName = '' AND ScriptName = '';

-- Target 46 uses the location of the hanging actor for the original summon.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
     ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES (13, 1, 167545, 0, 0, 31, 0, 3, 83686, 0, 0, 'Unhooking - hanging Greblin is the summon destination'),
       (19, 0, 37511, 0, 0, 8, 0, 35970, 0, 0, 0, 'Dizzy Sparkshift - Preservation Capitalization rewarded'),
       (19, 0, 37511, 0, 0, 8, 0, 35972, 0, 0, 0, 'Dizzy Sparkshift - Ogre Onslaught rewarded');

-- Ground position from the quest POI and the Legion terrain at that point.
INSERT IGNORE INTO creature (guid, id, map, zoneId, areaId, spawnMask, phaseMask,
    position_x, position_y, position_z, orientation, spawntimesecs)
VALUES (25310670, 83734, 1116, 6755, 7303, 1, 1, 3995.0, 7060.0, 66.686, 0.421459, 120);

-- Each native quest chest already carries its own guaranteed quest item.
INSERT IGNORE INTO gameobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask,
    position_x, position_y, position_z, orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
VALUES (25310671, 233510, 1116, 6755, 7303, 1, 1, 3953.0, 7159.0, 77.975, 0, 0, 0, 0, 1, 45, 255, 1),
       (25310672, 233554, 1116, 6755, 7303, 1, 1, 4212.0, 7281.0, 99.516, 0, 0, 0, 0, 1, 45, 255, 1),
       (25310673, 233516, 1116, 6755, 7303, 1, 1, 4120.0, 7224.0, 94.838, 0, 0, 0, 0, 1, 45, 255, 1);

UPDATE quest_template_addon SET PrevQuestID = 35945 WHERE ID IN (35970, 35972) AND PrevQuestID = 0;
UPDATE quest_template_addon SET PrevQuestID = 35973 WHERE ID = 37517 AND PrevQuestID = 0;

COMMIT;
