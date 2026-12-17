-- WorldSafeLocs 5462 is the neutral graveyard for Maelstrom zone 7745.
-- Use the ordinary Spirit Healer and keep it available in every hall phase.
INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation)
SELECT 14690050,6491,1469,7745,7752,823.793,1081.41,49.1878,4.77803
WHERE EXISTS (SELECT 1 FROM game_graveyard_zone WHERE id=5462 AND ghost_zone=7745 AND faction=0)
    AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14690050 OR (id=6491 AND map=1469 AND zoneId=7745));
