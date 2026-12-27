-- Trade District wall beside the route through Stormwind in The Imposter.
-- Supply a brief notice if the original page is absent.
INSERT IGNORE INTO page_text (ID,Text,NextPageID,PlayerConditionID,Flags,VerifiedBuild)
SELECT 5410,'Security notice from SI:7.$B$BStormwind is looking for Taoshi and the rogue accompanying her. Report any sightings to an SI:7 officer.',0,0,0,0
FROM gameobject_template
WHERE entry=252347 AND type=9 AND displayId=35959 AND Data0=5410;

INSERT IGNORE INTO gameobject
    (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,
     rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 11712130,252347,0,1519,5148,1,'7434',-8846.46,622,95.73,0.381,
     0.01560365,-0.08091569,0.18870586,0.97857002,300,255,1
FROM gameobject_template
WHERE entry=252347 AND type=9 AND displayId=35959 AND Data0=5410;
