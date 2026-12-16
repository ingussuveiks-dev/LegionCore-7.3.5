START TRANSACTION;

-- Alliance and Horde recover the same orders but report to their own leader.
UPDATE quest_template SET AllowableRaces=824181837
WHERE ID=32607 AND AllowableRaces=18446744073709551615;

-- The existing 26972 transport template uses path 3779 and passenger map 1133.
INSERT IGNORE INTO transports (guid,entry,name,ScriptName)
VALUES (24,218815,'Zandalari Ship, Isle of Thunder','');

UPDATE creature_template SET faction=16
WHERE entry=69272 AND faction=35 AND ScriptName='';

-- Passenger coordinates are local to the moving ship.
INSERT IGNORE INTO creature
    (guid,id,map,zoneId,areaId,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES
    (25312740,69272,1133,6507,6591,'',15.0,0.0,-0.65,0.0,180),
    (25312741,69201,1133,6507,6591,'',-25.0,0.0,3.30,3.141593,180);

COMMIT;
