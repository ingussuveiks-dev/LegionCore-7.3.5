START TRANSACTION;

-- Restore the parked machine beside Skyguard Thann. The spawned vehicle
-- retains native spell 183057, kit 261 and the seven-point client path.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`) VALUES
    (910969,92340,1464,6723,7522,1,1,3878.83,-1320.92,90.75,0);

UPDATE `creature_template` SET `npcflag`=`npcflag` | 1, `ScriptName`='npc_tanaan_signal_machine'
WHERE `entry`=92340 AND `VehicleId`=0 AND `ScriptName`='';

UPDATE `creature_template` SET `VehicleId`=261, `ScriptName`='npc_tanaan_signal_flight'
WHERE `entry`=92339 AND `VehicleId` IN(0,261) AND `ScriptName`='';

COMMIT;
