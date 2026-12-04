START TRANSACTION;

-- Restore the Throne of Kil'jaeden beacons on the playable Tanaan map.
INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
    (910956,241443,1464,6723,7538,1,1,4970.83,-1058.42,303.461,0,0,0,0,1,300,100,1),
    (910957,241443,1464,6723,7538,1,1,5145.83,-1005.92,333.982,0,0,0,0,1,300,100,1),
    (910958,241443,1464,6723,7538,1,1,5236.83,-1021.67,342.347,0,0,0,0,1,300,100,1),
    (910959,241443,1464,6723,7538,1,1,5257.83,-1200.17,335.167,0,0,0,0,1,300,100,1),
    (910960,241443,1464,6723,7538,1,1,5243.83,-1457.42,304.383,0,0,0,0,1,300,100,1);

UPDATE `gameobject_template` SET `ScriptName`='go_tanaan_telemetry_beacon'
WHERE `entry`=241443 AND `type`=10 AND `Data0`=2173 AND `Data10`=183320 AND `ScriptName`='';

COMMIT;
