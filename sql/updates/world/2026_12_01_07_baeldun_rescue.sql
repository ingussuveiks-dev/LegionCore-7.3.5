START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID`=25120 WHERE `ID` IN (25153,25163) AND `PrevQuestID`=0;

-- The authentic debris click opens the original seat occupied by a Survivor.
UPDATE `creature_template` SET `VehicleId`=693,`ScriptName`='npc_baeldun_burning_debris'
WHERE `entry`=39238 AND `VehicleId`=0 AND `ScriptName`='' AND `AIName`=''
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=39238 AND `accessory_entry`=39218 AND `seat_id`=0)
  AND EXISTS (SELECT 1 FROM `npc_spellclick_spells` WHERE `npc_entry`=39238 AND `spell_id`=73679 AND `cast_flags`=1);

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 18,39238,click.`spell`,0,0,click.`type`,0,click.`value`,click.`value2`,0,0,0,'',click.`reason`
FROM (SELECT 46598 AS `spell`,31 AS `type`,3 AS `value`,39218 AS `value2`,'Only the original survivor can enter the debris seat' AS `reason`
      UNION ALL SELECT 73679,9,25153,0,'Digging requires the active Bael''dun Rescue quest') click
WHERE NOT EXISTS (SELECT 1 FROM `conditions` old WHERE old.`SourceTypeOrReferenceId`=18 AND old.`SourceGroup`=39238
                  AND old.`SourceEntry`=click.`spell` AND old.`ConditionTypeOrReference`=click.`type` AND old.`ConditionValue1`=click.`value`);

UPDATE `gameobject_template` SET `ScriptName`='go_baeldun_emergency_fire_valve'
WHERE `entry`=202562 AND `type`=1 AND `data1`=93 AND `data3`=202561 AND `ScriptName`='' AND `AIName`='';
UPDATE `gameobject_template` SET `flags`=`flags` | 16
WHERE `entry`=202561 AND `type`=6 AND `data3`=73664;

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT spell.`id`,spell.`name` FROM (SELECT 73664 AS `id`,'spell_baeldun_emergency_fire_cue' AS `name`
                                   UNION ALL SELECT 73670,'spell_baeldun_inferno') spell
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` old WHERE old.`spell_id`=spell.`id` AND old.`ScriptName`=spell.`name`);

-- Exterior guide coordinates and original interior floors from the Legion map.
-- Mask 2 and phase 170 leave standing keep actors in their original phase.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
                        `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`unit_flags`)
SELECT site.`guid`,site.`entry`,1,4709,site.`area`,1,2,'170',site.`x`,site.`y`,site.`z`,site.`o`,45,770
FROM (SELECT 25190045 AS `guid`,39218 AS `entry`,4856 AS `area`,-4089.0 AS `x`,-2307.0 AS `y`,124.913 AS `z`,1.25 AS `o`
      UNION ALL SELECT 25190046,39220,4872,-4102.0,-2319.6,126.11,0.72
      UNION ALL SELECT 25190047,38152,4872,-4098.0,-2370.0,126.13,3.8
      UNION ALL SELECT 25190048,39238,4872,-4100.0,-2328.0,126.128,2.7
      UNION ALL SELECT 25190049,39238,4872,-4097.0,-2336.0,126.130,0.8
      UNION ALL SELECT 25190050,39238,4872,-4073.0,-2338.0,127.519,1.3
      UNION ALL SELECT 25190051,39238,4872,-4060.0,-2331.0,127.519,3.1
      UNION ALL SELECT 25190052,39238,4872,-4051.0,-2349.0,126.130,5.1
      UNION ALL SELECT 25190053,39238,4872,-4083.0,-2346.0,126.130,0.3
      UNION ALL SELECT 25190054,39238,4872,-4049.0,-2354.0,126.130,4.0
      UNION ALL SELECT 25190055,39238,4872,-4075.0,-2366.0,126.130,3.6
      UNION ALL SELECT 25190056,39238,4872,-4077.0,-2373.0,126.130,0.1
      UNION ALL SELECT 25190057,39238,4872,-4063.0,-2387.0,126.130,1.5
      UNION ALL SELECT 25190058,39238,4872,-4087.0,-2386.0,124.743,3.2
      UNION ALL SELECT 25190059,39238,4872,-4086.0,-2404.0,125.298,0.5
      UNION ALL SELECT 25190060,39238,4872,-4057.0,-2417.0,126.134,2.6
      UNION ALL SELECT 25190061,39207,4872,-4100.0,-2328.0,126.128,0.0
      UNION ALL SELECT 25190062,39213,4872,-4073.0,-2338.0,127.519,0.0
      UNION ALL SELECT 25190063,39207,4872,-4051.0,-2349.0,126.130,0.0
      UNION ALL SELECT 25190064,39213,4872,-4077.0,-2373.0,126.130,0.0
      UNION ALL SELECT 25190065,39207,4872,-4087.0,-2386.0,124.743,0.0
      UNION ALL SELECT 25190066,39213,4872,-4057.0,-2417.0,126.134,0.0
      UNION ALL SELECT 25190067,39227,4872,-4101.0,-2321.0,126.105,0.0
      UNION ALL SELECT 25190068,39227,4872,-4083.0,-2346.0,126.130,0.0
      UNION ALL SELECT 25190069,39227,4872,-4075.0,-2366.0,126.130,0.0
      UNION ALL SELECT 25190070,39227,4872,-4063.0,-2387.0,126.130,0.0
      UNION ALL SELECT 25190071,39227,4872,-4057.0,-2417.0,126.134,0.0) site
WHERE NOT EXISTS (SELECT 1 FROM `creature` old WHERE old.`guid`=site.`guid`);

INSERT INTO `creature_addon` (`guid`,`bytes1`,`auras`)
SELECT c.`guid`,CASE c.`id` WHEN 38152 THEN 7 WHEN 39207 THEN 0 WHEN 39213 THEN 0 ELSE 1 END,
       CASE WHEN c.`id` IN (39207,39213) THEN '73671' ELSE '' END
FROM `creature` c
WHERE ((c.`guid` BETWEEN 25190045 AND 25190047 AND c.`id` IN (39218,39220,38152))
       OR (c.`guid` BETWEEN 25190061 AND 25190066 AND c.`id` IN (39207,39213)))
  AND c.`map`=1 AND c.`phaseMask`=2 AND c.`PhaseId`='170'
  AND NOT EXISTS (SELECT 1 FROM `creature_addon` old WHERE old.`guid`=c.`guid`);

-- Each wall valve uses its original paired trap and nearby emergency system.
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
                          `position_x`,`position_y`,`position_z`,`orientation`,`rotation3`,`spawntimesecs`,`animprogress`,`state`)
SELECT valve.`guid`+kind.`offset`,kind.`entry`,1,4709,4872,1,2,'170',valve.`x`,valve.`y`,valve.`z`,valve.`o`,1,120,255,1
FROM (SELECT 25190045 AS `guid`,-4101.0 AS `x`,-2321.0 AS `y`,126.105 AS `z`,4.70 AS `o`
      UNION ALL SELECT 25190046,-4083.0,-2346.0,126.130,1.62
      UNION ALL SELECT 25190047,-4075.0,-2366.0,126.130,3.25
      UNION ALL SELECT 25190048,-4063.0,-2387.0,126.130,2.30
      UNION ALL SELECT 25190049,-4057.0,-2417.0,126.134,6.14) valve
CROSS JOIN (SELECT 0 AS `offset`,202562 AS `entry` UNION ALL SELECT 5,202561) kind
WHERE NOT EXISTS (SELECT 1 FROM `gameobject` old WHERE old.`guid`=valve.`guid`+kind.`offset`);

COMMIT;
