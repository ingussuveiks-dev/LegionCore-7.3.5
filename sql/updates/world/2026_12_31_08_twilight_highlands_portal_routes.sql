START TRANSACTION;

-- Talaa reports to Kurdran after the whirlpool cores have opened Highbank's portal.
UPDATE quest_template_addon SET PrevQuestID = 27537 WHERE ID = 27545 AND PrevQuestID = 0;
UPDATE quest_template_addon SET PrevQuestID = 27545 WHERE ID = 27621 AND PrevQuestID = 0;

-- Legion moved the Orgrimmar turn-ins and successor offers to Saurfang.
INSERT INTO creature_queststarter (id, quest)
SELECT 14720, q.ID FROM quest_template q
JOIN creature_template t ON t.entry = 14720
WHERE q.ID IN (26830, 26840)
  AND NOT EXISTS (SELECT 1 FROM creature_queststarter s WHERE s.id = 14720 AND s.quest = q.ID);

-- The native addon already requires Muddied Waters (26784).
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 19, 0, 26798, 0, 0, 8, 0, 26788, 'Dragonmaw report also requires Cementing Our Victory'
WHERE NOT EXISTS (SELECT 1 FROM conditions c WHERE c.SourceTypeOrReferenceId = 19 AND c.SourceEntry = 26798
    AND c.ElseGroup = 0 AND c.ConditionTypeOrReference = 8 AND c.ConditionTarget = 0 AND c.ConditionValue1 = 26788);

-- The outbound portal positions are preserved in the later TDB archive.
UPDATE gameobject_template SET type = 22, Data0 = 82450, faction = 2201
WHERE entry = 204876 AND type = 5 AND Data0 = 0 AND name = 'Dragonmaw Portal';
UPDATE gameobject_template SET type = 22, Data0 = 85546, faction = 1732
WHERE entry = 205248 AND type = 5 AND Data0 = 0 AND name = 'Stormwind Portal';

INSERT INTO gameobject (guid, id, map, zoneId, areaId, spawnMask, phaseMask, PhaseId,
    position_x, position_y, position_z, orientation, rotation0, rotation1, rotation2, rotation3, spawntimesecs, animprogress, state)
SELECT p.guid, p.entry, 0, 4922, p.area, 1, 1, '', p.x, p.y, p.z, p.yaw, 0, 0, p.r2, p.r3, 120, 255, 1
FROM (
    SELECT 540900 AS guid, 204876 AS entry, 5136 AS area, -4050.35 AS x, -6322.48 AS y, 38.1723 AS z,
           5.044 AS yaw, -0.580703 AS r2, 0.814116 AS r3, 82450 AS spell
    UNION ALL SELECT 540901, 205248, 5140, -4892.11, -6624.21, 10.8372, 5.41052, 0.422619, -0.906308, 85546
) p
JOIN gameobject_template t ON t.entry = p.entry AND t.type = 22 AND t.Data0 = p.spell
WHERE NOT EXISTS (SELECT 1 FROM gameobject g WHERE g.guid = p.guid OR (g.id = p.entry AND g.map = 0 AND g.areaId = p.area));

-- Use the 7.3.5 TDB destinations for the two missing native teleports.
INSERT INTO spell_target_position (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT p.spell, p.map, p.x, p.y, p.z, p.yaw
FROM (
    SELECT 82450 AS spell, 1 AS map, 2047.33 AS x, -4378.39 AS y, 99.0858 AS z, 3.94416 AS yaw
    UNION ALL SELECT 85546, 0, -8190.56, 416.829, 116.856, 2.61616
) p
WHERE NOT EXISTS (SELECT 1 FROM spell_target_position s WHERE s.id = p.spell);

-- The original world trigger casts without an explicit player for the admission conditions.
UPDATE gameobject_template SET ScriptName = 'go_twilight_highlands_portal'
WHERE type = 22 AND ScriptName = ''
  AND ((entry = 204876 AND Data0 = 82450) OR (entry = 207686 AND Data0 = 82621)
    OR (entry = 205248 AND Data0 = 85546) OR (entry = 207694 AND Data0 = 85545));

COMMIT;
