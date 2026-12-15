-- The original choice is available from Thrall in the Maelstrom after accepting The Elements Call.
-- The Crumbling Depths copy of Thrall shares the entry and gossip script.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (17, 0, 205790, 0, 0, 22, 0, 1503, 0, 0, 1, 0, '', 'Shaman artifact choice - outside Crumbling Depths'),
    (15, 19365, 0, 0, 0, 22, 0, 1503, 0, 0, 1, 0, '', 'Shaman artifact choice - hide Thrall option in Crumbling Depths');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
    (32, 0, 266, 0, 0, 15, 0, 64, 0, 0, 0, 0, '', 'Shaman artifact choice - class'),
    (32, 0, 266, 0, 0, 22, 0, 1503, 0, 0, 1, 0, '', 'Shaman artifact choice - outside Crumbling Depths'),
    (32, 0, 266, 0, 0, 27, 0, 98, 3, 0, 0, 0, '', 'Shaman artifact choice - minimum level'),
    (32, 0, 266, 0, 0, 9, 0, 41335, 0, 0, 0, 0, '', 'Shaman artifact choice - The Elements Call active'),
    (32, 0, 266, 0, 1, 15, 0, 64, 0, 0, 0, 0, '', 'Shaman artifact choice - class'),
    (32, 0, 266, 0, 1, 22, 0, 1503, 0, 0, 1, 0, '', 'Shaman artifact choice - outside Crumbling Depths'),
    (32, 0, 266, 0, 1, 27, 0, 98, 3, 0, 0, 0, '', 'Shaman artifact choice - minimum level'),
    (32, 0, 266, 0, 1, 28, 0, 41335, 0, 0, 0, 0, '', 'Shaman artifact choice - The Elements Call complete'),
    (32, 0, 266, 0, 2, 15, 0, 64, 0, 0, 0, 0, '', 'Shaman artifact choice - class'),
    (32, 0, 266, 0, 2, 22, 0, 1503, 0, 0, 1, 0, '', 'Shaman artifact choice - outside Crumbling Depths'),
    (32, 0, 266, 0, 2, 27, 0, 98, 3, 0, 0, 0, '', 'Shaman artifact choice - minimum level'),
    (32, 0, 266, 0, 2, 8, 0, 41335, 0, 0, 0, 0, '', 'Shaman artifact choice - The Elements Call rewarded');

-- Offer the first selection from level 98, or recover the selected route after abandonment.
-- Later selections require a real acquisition reward and level 102.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
     `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
WITH routes AS (
    SELECT 587 AS `response`, 40224 AS `quest`, 41328 AS `chosen`
    UNION ALL SELECT 588, 39771, 41329
    UNION ALL SELECT 589, 40341, 41330
)
SELECT 33, 0, route.`response`, 0, 0, 14, 0, route.`quest`, 0, 0, 0, 0, '',
       'Shaman artifact choice - route available'
FROM routes route
UNION ALL
SELECT 33, 0, route.`response`, 0, 0, 14, 0, previous.`chosen`, 0, 0, 0, 0, '',
       'Shaman artifact choice - no first selection recorded'
FROM routes route CROSS JOIN routes previous
UNION ALL
SELECT 33, 0, route.`response`, 0, 0, 8, 0, previous.`quest`, 0, 0, 1, 0, '',
       'Shaman artifact choice - no first acquisition rewarded'
FROM routes route JOIN routes previous ON previous.`response` <> route.`response`
UNION ALL
SELECT 33, 0, route.`response`, 0, 1, 14, 0, route.`quest`, 0, 0, 0, 0, '',
       'Shaman artifact choice - abandoned route available again'
FROM routes route
UNION ALL
SELECT 33, 0, route.`response`, 0, 1, 8, 0, route.`chosen`, 0, 0, 0, 0, '',
       'Shaman artifact choice - retry previous selection'
FROM routes route
UNION ALL
SELECT 33, 0, route.`response`, 0, previous.`response` - 585, 14, 0, route.`quest`, 0, 0, 0, 0, '',
       'Shaman artifact choice - additional route available'
FROM routes route JOIN routes previous ON previous.`response` <> route.`response`
UNION ALL
SELECT 33, 0, route.`response`, 0, previous.`response` - 585, 8, 0, previous.`quest`, 0, 0, 0, 0, '',
       'Shaman artifact choice - first acquisition rewarded'
FROM routes route JOIN routes previous ON previous.`response` <> route.`response`
UNION ALL
SELECT 33, 0, route.`response`, 0, previous.`response` - 585, 27, 0, 102, 3, 0, 0, 0, '',
       'Shaman artifact choice - additional selection level'
FROM routes route JOIN routes previous ON previous.`response` <> route.`response`;
