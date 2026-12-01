START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_marley_flight_giver'
WHERE `entry`=39155 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature` WHERE `guid`=91087 AND `id`=39155 AND `map`=1);
UPDATE `creature_template` SET `ScriptName`='npc_marley_flight_controller'
WHERE `entry`=39182 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `VehicleId`=219,`ScriptName`='npc_marley_flying_machine'
WHERE `entry`=39179 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=39179 AND `accessory_entry`=39184 AND `seat_id`=0)
  AND EXISTS (SELECT 1 FROM `creature_template_wdb` WHERE `Entry`=39179 AND `Displayid1`=22878 AND `MovementInfoID`=140);
UPDATE `creature_template` SET `ScriptName`='npc_marley_wounded'
WHERE `entry`=39188 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_marley_spirit_bomb'
WHERE `entry`=39189 AND `AIName`='' AND `ScriptName`='npc_spirit_bomb';

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 73573,'spell_marley_board' FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id`=73573 AND `ScriptName`='spell_marley_board');

-- The flight starts after both digsite assignments. Existing accepted logs
-- retain the ordinary turn-in admission when the landing is complete.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 19,0,25120,0,0,8,0,source.`quest`,0,0,0,0,'','Marley requires both rewarded digsite assignments'
FROM (SELECT 25106 AS `quest` UNION ALL SELECT 25108) source
WHERE NOT EXISTS (SELECT 1 FROM `conditions` old
    WHERE old.`SourceTypeOrReferenceId`=19 AND old.`SourceEntry`=25120 AND old.`ElseGroup`=0
      AND old.`ConditionTypeOrReference`=8 AND old.`ConditionValue1`=source.`quest`);

-- Both interior POI coordinates have supporting geometry. Reuse the
-- original keg and its quest-required native mug loot.
INSERT INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
     `position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,
     `spawntimesecs`,`animprogress`,`state`)
SELECT keg.`guid`,202567,1,4709,4872,1,1,'',keg.`x`,keg.`y`,keg.`z`,0,0,0,0,1,120,255,1
FROM (SELECT 25190043 AS `guid`,-4084.0 AS `x`,-2401.0 AS `y`,126.169 AS `z`
      UNION ALL SELECT 25190044,-4039.0,-2385.0,125.298) keg
WHERE EXISTS (SELECT 1 FROM `gameobject_loot_template` WHERE `entry`=202567 AND `item`=52491 AND `QuestRequired`=1)
  AND NOT EXISTS (SELECT 1 FROM `gameobject` old WHERE old.`guid`=keg.`guid`)
  AND NOT EXISTS (SELECT 1 FROM `gameobject` old WHERE old.`id`=202567 AND old.`map`=1
                    AND ABS(old.`position_x`-keg.`x`)<1 AND ABS(old.`position_y`-keg.`y`)<1);

COMMIT;
