-- The original patient entries keep their Legion WDB appearances. Reconstruct the
-- placements from the 7.3.5 quest POI and the matching map collision heights.
INSERT IGNORE INTO `creature_template` (`entry`,`minlevel`,`maxlevel`)
VALUES (111541,98,98),(111561,98,98),(111578,98,98),(111834,98,98),
       (111835,98,98),(111836,98,98),(111837,98,98);

UPDATE `creature_template`
SET `npcflag`=`npcflag`|1, `unit_flags`=`unit_flags`|2, `ScriptName`='npc_field_medic_patient'
WHERE `entry` IN (105593,106508,106853,106987,107012,107013,107033,107043,
                  111541,111561,111578,111834,111835,111836,111837)
  AND `AIName`='' AND `ScriptName`='';

-- Preserve the existing Fevered Plea placement. Replace its unguarded gossip credit.
UPDATE `creature_template`
SET `AIName`='', `ScriptName`='npc_field_medic_patient', `npcflag`=`npcflag`|1, `unit_flags`=`unit_flags`|2
WHERE `entry`=111401 AND `AIName`='SmartAI' AND `ScriptName`='';

-- Fevered Plea retains its existing supply objective and native turn-in consumption.
UPDATE `quest_objectives` SET `Flags`=`Flags` & ~4
WHERE `ID`=285629 AND `QuestID`=42250 AND `Type`=1 AND `ObjectID`=136654 AND `Amount`=3;

INSERT IGNORE INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
VALUES
 (25300800,105593,1220,7541,7541,1,3993,2786,181.724,0,120),
 (25300801,106508,1220,7541,8586,1,4331,2136,4.3898,0,120),
 (25300802,106853,1220,7541,7610,1,2330,2224,261.137,0,120),
 (25300803,106987,1220,7334,7349,1,-545,7359,40.042,0,120),
 (25300804,107013,1220,7334,8662,1,899,7020,432.635,0,120),
 (25300805,111541,1220,7558,7666,1,3004,5891,284.802,0,120),
 (25300806,111561,1220,7558,7558,1,2608,6111,203.451,0,120),
 (25300807,107012,1220,7558,7689,1,1784,6878,46.4656,0,120),
 (25300808,107012,1220,7558,7689,1,1781,6878,48.6829,0,120),
 (25300809,107012,1220,7558,7689,1,1787,6878,44.9582,0,120),
 (25300810,107012,1220,7558,7689,1,1784,6875,45.7602,0,120),
 (25300811,107012,1220,7558,7689,1,1784,6881,44.9074,0,120),
 (25300812,111578,1220,7503,7728,1,4914,4792,996.457,0,120),
 (25300813,107033,1220,7503,8089,1,3507,3672,927.048,0,120),
 (25300814,107043,1220,7503,7883,1,6422,4725,20.8936,0,120),
 (25300815,111834,1220,7503,7883,1,6419,4725,21.8884,0,120),
 (25300816,111835,1220,7503,7883,1,6425,4725,19.8492,0,120),
 (25300817,111836,1220,7503,7883,1,6422,4722,21.0013,0,120),
 (25300818,111837,1220,7503,7883,1,6422,4728,20.9919,0,120);

-- TDB 735.00 (25549), Order Resources alongside the original reward handling.
UPDATE `quest_template`
SET `RewardCurrencyID1`=1220,
    `RewardCurrencyQty1`=CASE
        WHEN `ID` IN (41985,42250,42303,42323) THEN 15
        WHEN `ID` IN (42255,42308,42309) THEN 20
        WHEN `ID` IN (42215,42245) THEN 25
        WHEN `ID` IN (42058,42333) THEN 30
        WHEN `ID`=42334 THEN 45
    END
WHERE `ID` IN (41985,42058,42215,42245,42250,42255,42303,42308,42309,42323,42333,42334)
  AND `RewardCurrencyID1`=0 AND `RewardCurrencyQty1`=0;
