-- Use the eight existing fire/smoke placements. Nearby decorative objects keep their own state.
UPDATE `gameobject` SET `spawntimesecs`=-600
WHERE `guid`=55622 AND `id`=149018 AND `map`=0 AND `zoneId`=51 AND `spawntimesecs`=600;
INSERT IGNORE INTO `event_scripts` (`id`,`delay`,`command`,`datalong`,`datalong2`,`dataint`,`x`,`y`,`z`,`o`) VALUES
(3201,2,9,55626,600,0,0,0,0,0), (3201,2,9,55623,600,0,0,0,0,0),
(3202,2,9,55625,600,0,0,0,0,0), (3202,2,9,55622,600,0,0,0,0,0),
(3203,2,9,55624,600,0,0,0,0,0), (3203,2,9,55621,600,0,0,0,0,0),
(3204,2,9,55631,600,0,0,0,0,0), (3204,2,9,55630,600,0,0,0,0,0);

-- The now-unoffered Classic quest used the same torch and was replaced before Legion.
INSERT IGNORE INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`)
VALUES (1,3463,0,'','','Deprecated quest: Set Them Ablaze! (removed in 4.0.3a)');
