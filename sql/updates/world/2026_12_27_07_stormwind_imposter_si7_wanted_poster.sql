-- Wanted notice on the plaza-facing right pier of the SI:7 courtyard arch.
INSERT IGNORE INTO gameobject
    (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,
     rotation0,rotation1,rotation2,rotation3,spawntimesecs,animprogress,state)
SELECT 11712131,252347,0,1519,5149,1,'7434',-8750.36,372.88,104.1,0.67195,
     0.02564516,-0.07343668,0.32869089,0.94122881,300,255,1
FROM gameobject_template
WHERE entry=252347 AND type=9 AND displayId=35959 AND Data0=5410
    AND EXISTS (SELECT 1 FROM page_text WHERE ID=5410 AND Text<>'');
