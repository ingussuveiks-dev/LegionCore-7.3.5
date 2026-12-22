-- Reconnect Ravandwyr's existing replacement dialogue to the real staff.
START TRANSACTION;

UPDATE `creature_template`
SET `AIName`='SmartAI'
WHERE `entry`=19217 AND `gossip_menu_id`=7981 AND `AIName`='' AND `ScriptName`='';

-- The archived spell 35378 is missing from this client data. Use ordinary item storage.
INSERT INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,
 `action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
(19217,0,7,8,62,7981,0,56,28455,1,7,'Ravandwyr - Replace missing Vargoth staff through gossip'),
(19217,0,8,0,61,0,0,72,0,0,7,'Ravandwyr - Close gossip after staff replacement')
ON DUPLICATE KEY UPDATE `link`=`smart_scripts`.`link`;

-- Apply the same predicates to display and execution. Keep recovery available for the
-- final image offer, which also needs the staff after turning in Kanthin's quest.
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT source.`Type`,source.`GroupId`,source.`Entry`,0,rule.`Branch`,rule.`Type`,0,rule.`Value1`,rule.`Value2`,rule.`Value3`,
       rule.`Negative`,0,'',rule.`Reason`
FROM (SELECT 15 AS `Type`,7981 AS `GroupId`,0 AS `Entry` UNION ALL SELECT 22,8,19217) source
CROSS JOIN (
    SELECT 0 AS `Branch`,2 AS `Type`,28455 AS `Value1`,1 AS `Value2`,1 AS `Value3`,1 AS `Negative`,'Ravandwyr - Staff missing' AS `Reason`
    UNION ALL SELECT 0,8,10174,0,0,0,'Ravandwyr - Rewarded Curse of the Violet Tower'
    UNION ALL SELECT 0,8,10209,0,0,1,'Ravandwyr - Kanthin turn-in pending'
    UNION ALL SELECT 1,2,28455,1,1,1,'Ravandwyr - Staff missing for final image offer'
    UNION ALL SELECT 1,8,10209,0,0,0,'Ravandwyr - Rewarded Summoner Kanthin''s Prize'
    UNION ALL SELECT 1,8,10176,0,0,1,'Ravandwyr - Ar''kelos turn-in pending'
) rule
WHERE source.`Type` IN (15,22)
ON DUPLICATE KEY UPDATE `Comment`=`conditions`.`Comment`;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=259042 AND o.`Type`=1 AND o.`ObjectID`=28479 AND o.`Amount`=1
SET q.`ItemDrop1`=28479, q.`ItemDropQuantity1`=1
WHERE q.`ID`=10209 AND q.`StartItem`=28455 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=19657 AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=28479 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-49.5732)<0.00005;

SELECT COUNT(*) INTO @glacius_stone_source
FROM `creature_loot_template`
WHERE `Entry`=19657 AND `Item`=28479 AND `Chance`=100 AND `QuestRequired`=1
    AND `Currency`=0 AND `Reference`=0 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;

DELETE FROM `creature_loot_template`
WHERE @glacius_stone_source=1 AND `Item`=28479
    AND `Currency`=0 AND `Reference`=0 AND `QuestRequired`=1 AND `LootMode`=0
    AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1 AND `Shared`=0
    AND ((`Entry`=20139 AND ABS(`Chance`-0.0682)<0.000001)
      OR (`Entry`=20207 AND ABS(`Chance`-0.0025)<0.000001));

COMMIT;
