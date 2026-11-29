-- Avana's own dispatch uses the original start spawn and 17 route points.
-- Leave other static Nightsabers and their spell-click data in place.
START TRANSACTION;
SET @avana_scope := (
    (SELECT COUNT(*) FROM `creature_template` WHERE `entry` IN (33445,33451) AND `AIName`='SmartAI' AND `ScriptName`='' AND `VehicleId`=0)=2
    AND EXISTS (SELECT 1 FROM `creature` WHERE `guid`=146731858 AND `id`=33451 AND `map`=1)
    AND (SELECT COUNT(*) FROM `waypoints` WHERE `entry`=33451)=17
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=33445 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=62 AND `event_param1`=10339 AND `event_param2`=0)
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10339 AND `SourceEntry`=0)
);
INSERT INTO `conditions`
  (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 15,10339,0,0,q.branch,q.type,0,q.quest,0,0,0,0,'','Avana nightsaber admission'
FROM (
    SELECT 0 branch, 28 type, 13646 quest UNION ALL SELECT 1,9,13646 UNION ALL SELECT 2,8,13646
    UNION ALL SELECT 3,28,13645 UNION ALL SELECT 4,9,13645
    UNION ALL SELECT 5,28,1020 UNION ALL SELECT 6,9,1020
    UNION ALL SELECT 7,28,26474 UNION ALL SELECT 8,9,26474
) q WHERE @avana_scope;
UPDATE `creature_template` SET `ScriptName`='npc_ashenvale_sentinel_avana' WHERE @avana_scope AND `entry`=33445;
UPDATE `creature_template` SET `ScriptName`='npc_ashenvale_avana_nightsaber' WHERE @avana_scope AND `entry`=33451;
COMMIT;
