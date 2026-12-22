-- The matching TDB 735.00 world data has one Grel'borg with one guaranteed quest tiara.
START TRANSACTION;

SELECT COUNT(*) INTO @perenolde_original_spawn
FROM `creature`
WHERE `guid`=131648 AND `id`=2417 AND `map`=0 AND `zoneId`=267 AND `areaId`=281 AND `phaseMask`=1
    AND ABS(`position_x`-588.219)<0.001 AND ABS(`position_y`+329.957)<0.001 AND `spawntimesecs`=120;

DELETE FROM `creature`
WHERE @perenolde_original_spawn=1 AND `guid`=344217 AND `id`=2417 AND `map`=0 AND `zoneId`=267 AND `areaId`=281
    AND `phaseMask`=1 AND COALESCE(`PhaseId`,'') IN ('','0') AND `spawnMask`=1 AND `MovementType`=0
    AND ABS(`position_x`-497.023)<0.001 AND ABS(`position_y`+232.224)<0.001 AND `spawntimesecs`=180
    AND NOT EXISTS (SELECT 1 FROM `creature_addon` WHERE `guid`=344217)
    AND NOT EXISTS (SELECT 1 FROM `creature_formations` WHERE `leaderGUID`=344217 OR `memberGUID`=344217)
    AND NOT EXISTS (SELECT 1 FROM `creature_movement_override` WHERE `SpawnId`=344217)
    AND NOT EXISTS (SELECT 1 FROM `conversation_creature` WHERE `creatureGuid`=344217)
    AND NOT EXISTS (SELECT 1 FROM `linked_respawn` WHERE `guid`=344217 OR `linkedGuid`=344217)
    AND NOT EXISTS (SELECT 1 FROM `game_event_creature` WHERE `guid`=344217)
    AND NOT EXISTS (SELECT 1 FROM `pool_creature` WHERE `guid`=344217)
    AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid`=-344217 AND `source_type`=0);

INSERT INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`event_type`,`event_flags`,`event_param1`,`event_param2`,
 `event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(2417,0,0,16,512,6742,40,22000,25000,11,6742,2,7,'Grel\'borg - Cast Bloodlust on Friendlies Missing Buff'),
(2417,0,1,0,0,5000,8000,12000,15000,11,11990,0,4,'Grel\'borg - Cast Rain of Fire'),
(2417,0,2,2,512,0,70,22000,25000,11,4979,2,1,'Grel\'borg - Cast Quick Flame Ward at 70% HP')
ON DUPLICATE KEY UPDATE `link`=`smart_scripts`.`link`;

UPDATE `quest_template` q
JOIN `quest_objectives` o ON o.`QuestID`=q.`ID` AND o.`ID`=253190 AND o.`Type`=1 AND o.`ObjectID`=3684 AND o.`Amount`=1
SET q.`ItemDrop1`=3684, q.`ItemDropQuantity1`=1
WHERE q.`ID`=543 AND q.`StartItem`=0 AND q.`FlagsEx`=0 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `creature_loot_template` l
JOIN `creature_template` c ON c.`entry`=2417 AND c.`lootid`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Item`=3684 AND l.`Currency`=0 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=0
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND l.`Shared`=0 AND ABS(l.`Chance`-71.5398)<0.00005;

COMMIT;
