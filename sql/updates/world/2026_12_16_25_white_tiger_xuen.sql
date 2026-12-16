-- Xuen's world template also serves the Pandaria trials. The scenario copy needs gossip only.
UPDATE `creature`
SET `npcflag` = 1
WHERE `guid` = 371066 AND `id` = 60968 AND `map` = 1526 AND `npcflag` = 0;

-- The entrance Xuen walks here via path 6096800 and continues into the final room.
DELETE duplicate FROM `creature` duplicate
JOIN `creature` guide ON guide.`guid` = 371066 AND guide.`map` = 1526 AND guide.`id` = 60968
WHERE duplicate.`guid` = 146804357 AND duplicate.`map` = guide.`map` AND duplicate.`id` = guide.`id`
  AND ABS(duplicate.`position_x` - 3488.29) < 0.01 AND ABS(duplicate.`position_y` - 674.478) < 0.01;
