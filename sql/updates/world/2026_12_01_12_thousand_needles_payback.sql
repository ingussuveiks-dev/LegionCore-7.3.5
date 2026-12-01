-- Restore the Alliance A Little Payback questgiver on the Speedbarge deck.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,
                        `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 25190072,40591,1,400,5041,1,1,-6111.814,-3867.091,6.192,3.10669,300
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=25190072 OR (`id`=40591 AND `map`=1))
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=40591 AND (`npcflag` & 2)=2)
  AND EXISTS (SELECT 1 FROM `creature_queststarter` WHERE `id`=40591 AND `quest`=25588)
  AND EXISTS (SELECT 1 FROM `creature_questender` WHERE `id`=40591 AND `quest`=25588);
