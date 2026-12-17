-- Use the named Temple of Earth and Chamber of Respite recruits only.
UPDATE creature_template
SET ScriptName='npc_deepholm_rally_recruit'
WHERE entry IN(43836,44631,44633,44634,44642,44676,44678,45034)
  AND ScriptName='' AND AIName='';

-- This Windspeaker is the original recruitment entry. His other Deepholm roles keep their spawns.
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,npcflag)
SELECT 14620019,43836,646,5042,5303,1,1,970.712,606.120,-56.9074,1.05,120,1
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620019 OR (id=43836 AND map=646 AND areaId IN(5303,5395)));

-- Use the unencumbered chamber role for Jalara. The later actor has its own visibility auras.
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,npcflag)
SELECT 14620020,44633,646,5042,5303,1,1,1027.83,553.08,-49.3348,1.45,120,1
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620020 OR (id=44633 AND map=646 AND areaId IN(5303,5395)));

UPDATE creature
SET npcflag=npcflag|1
WHERE map=646 AND (guid,id) IN
    ((156852,45034),(156853,44631),(156851,44634),(14620020,44633),
     (14620019,43836),(156849,44642),(157104,44678),(156159,44676));
