START TRANSACTION;

-- Restore Norman Powerspark's Alliance offer and the sensors on playable Tanaan.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (92545,38603);

INSERT IGNORE INTO `gameobject`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,
     `rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`) VALUES
    (910961,241444,1464,6723,7538,1,1,4964.18,-1074.70,290.853,0,0,0,0,1,300,100,1),
    (910962,241444,1464,6723,7538,1,1,5144.08,-1002.77,333.675,0,0,0,0,1,300,100,1),
    (910963,241444,1464,6723,7538,1,1,5235.78,-1022.72,342.328,0,0,0,0,1,300,100,1),
    (910964,241444,1464,6723,7538,1,1,5210.93,-1264.75,302.841,0,0,0,0,1,300,100,1),
    (910965,241444,1464,6723,7538,1,1,5244.18,-1462.67,304.573,0,0,0,0,1,300,100,1),
    (910966,241444,1464,6723,7538,1,1,5181.53,-1622.80,315.684,0,0,0,0,1,300,100,1),
    (910967,241444,1464,6723,7538,1,1,5004.38,-1427.49,301.920,0,0,0,0,1,300,100,1),
    (910968,241444,1464,6723,7538,1,1,4982.38,-1307.27,301.833,0,0,0,0,1,300,100,1);

UPDATE `gameobject_template` SET `ScriptName`='go_tanaan_telemetry_beacon'
WHERE `entry`=241444 AND `type`=10 AND `Data0`=2173 AND `Data10`=190825 AND `ScriptName`='';

COMMIT;
