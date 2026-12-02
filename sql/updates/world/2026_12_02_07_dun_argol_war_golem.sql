-- The original Anvil 44895 remains in place. Restore the missing partner
-- beside it and the authentic War Golem/EMP route used by both factions.
START TRANSACTION;

INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`equipment_id`,`position_x`,`position_y`,`position_z`,
 `orientation`,`spawntimesecs`,`curhealth`,`curmana`)
SELECT 902405,26405,571,394,4220,1,3317.76,-5112.08,300.462,1.78269,300,12762,3561
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `map`=571 AND `id`=26405);

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry` IN (26405,26406) AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `spell1`=61380,`spell2`=47911
WHERE `entry`=29005 AND `VehicleId`=149 AND `spell1`=0 AND `spell2`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(13,1,47911,0,0,31,0,3,26406,0,0,0,'','EMP targets The Anvil'),
(13,1,47911,0,0,36,0,0,0,0,0,0,'','The Anvil must be alive'),
(17,0,47911,0,0,29,0,26406,15,0,0,0,'','EMP requires a nearby living Anvil');

UPDATE `smart_scripts`
SET `event_type`=25,`comment`='Iron Thane Furyhammer - On Reset - Cast Furyhammer Immunity'
WHERE `entryorguid`=26405 AND `source_type`=0 AND `id`=0 AND `event_type`=1 AND `action_type`=11 AND `action_param1`=47922;

UPDATE `smart_scripts`
SET `event_type`=38,`event_flags`=0,`event_param1`=0,`event_param2`=1,
    `comment`='Iron Thane Furyhammer - Anvil disabled - Remove Furyhammer Immunity'
WHERE `entryorguid`=26405 AND `source_type`=0 AND `id`=2 AND `action_type`=28 AND `action_param1`=47922
  AND ((`event_type`=8 AND `event_param1`=47911) OR (`event_type`=38 AND `event_param1`=0 AND `event_param2`=1));

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,
 `action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,
 `target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`)
VALUES
(26405,0,3,0,38,0,100,0,1,1,0,0,0,11,47922,1,0,0,0,0,1,0,0,0,0,0,0,0,'Iron Thane Furyhammer - Anvil restored - Cast Furyhammer Immunity'),
(26406,0,2,0,8,0,100,0,47911,0,0,0,0,80,2640600,2,0,0,0,0,1,0,0,0,0,0,0,0,'The Anvil - On EMP - Run recovery sequence'),
(2640600,9,0,0,0,0,100,0,0,0,0,0,0,11,47923,1,0,0,0,0,1,0,0,0,0,0,0,0,'The Anvil - EMP - Cast Stunned'),
(2640600,9,1,0,0,0,100,0,500,500,0,0,0,45,0,1,0,0,0,0,19,26405,30,0,0,0,0,0,'The Anvil - EMP - Remove the Thane shield'),
(2640600,9,2,0,0,0,100,0,14500,14500,0,0,0,28,47923,0,0,0,0,0,1,0,0,0,0,0,0,0,'The Anvil - EMP ends - Remove Stunned'),
(2640600,9,3,0,0,0,100,0,0,0,0,0,0,45,1,1,0,0,0,0,19,26405,30,0,0,0,0,0,'The Anvil - EMP ends - Restore the Thane shield');

COMMIT;
