-- The original Proving Grounds actors and props are shared by native difficulties 1 and 12.
START TRANSACTION;
UPDATE `creature` SET `spawnMask`=4098
 WHERE `map`=1148 AND `spawnMask`=0 AND
 (`guid`,`id`) IN ((147040001,71820),(147040002,61638),(147040003,61636),(147040004,73328),
                   (147040005,73327),(147040006,73334),(147040007,73333),(147040008,73333));
UPDATE `gameobject` SET `spawnMask`=4098
 WHERE `map`=1148 AND `spawnMask`=0 AND
 (`guid`,`id`) IN ((147040001,211668),(147040002,211668),(147040003,222794),(147040004,221037),
                   (147040005,221037),(147040006,221037),(147040007,221037),(147040008,221037),
                   (147040009,221037),(147040010,221037),(147040011,221037));

INSERT IGNORE INTO `lfg_entrances` (`dungeonId`,`name`,`position_x`,`position_y`,`position_z`,`orientation`)
 SELECT 658,`name`,`position_x`,`position_y`,`position_z`,`orientation`
 FROM `lfg_entrances` WHERE `dungeonId`=640;
COMMIT;
