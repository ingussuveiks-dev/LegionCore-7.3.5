-- Use the native tier-three Lunarfall and Frostwall maps at the quest POIs.
INSERT INTO `gameobject`
    (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
     `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`)
VALUES (25300924,240357,1159,7078,7086,2,1,1906,80,83.528,0,1,120,255,1),
       (25300925,240358,1153,7004,7103,2,1,5478,4452,144.318,0,1,120,255,1)
ON DUPLICATE KEY UPDATE `guid`=`gameobject`.`guid`;

-- Each faction uses its own original item. Personal loot lets garrison
-- visitors interact without opening an empty shared container for the owner.
INSERT IGNORE INTO `gameobject_loot_template`
    (`Entry`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`)
VALUES (240358,122467,100,1,1,0,1,1);

UPDATE `gameobject_template`
SET `flags`=`flags` | 4, `Data30`=`Data1`
WHERE `entry` IN (240357,240358) AND `type`=3 AND `Data1`=`entry` AND `Data30`=0;

-- Either of the core's Battle Pet Training spells meets the same prerequisite.
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 19,0,route.quest,0,training.idx,gate.kind,0,
       CASE gate.kind WHEN 6 THEN route.team WHEN 22 THEN route.map ELSE training.spell END,
       0,0,0,0,'','Unearthed Magic - faction, tier-three garrison and Battle Pet Training'
FROM (SELECT 38241 AS quest,469 AS team,1159 AS map UNION ALL SELECT 38242,67,1153) AS route
CROSS JOIN (SELECT 0 AS idx,119467 AS spell UNION ALL SELECT 1,125610) AS training
CROSS JOIN (SELECT 6 AS kind UNION ALL SELECT 22 UNION ALL SELECT 25) AS gate;
