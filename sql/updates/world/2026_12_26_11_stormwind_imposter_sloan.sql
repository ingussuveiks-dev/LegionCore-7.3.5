-- Use the existing Stormwind Sloan at her ordinary station in the quest phase.
START TRANSACTION;

CREATE TEMPORARY TABLE imposter_sloan_station AS
SELECT id,map,zoneId,areaId,spawnMask,position_x,position_y,position_z,orientation,spawntimesecs
FROM creature WHERE guid=265972 AND id=1326 AND map=0 AND PhaseId='7435';

INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 11712103,id,map,zoneId,areaId,spawnMask,'7434',position_x,position_y,position_z,orientation,spawntimesecs
FROM imposter_sloan_station;

UPDATE creature_template SET ScriptName='npc_stormwind_imposter_sloan'
WHERE entry=1326 AND AIName='' AND ScriptName=''
  AND EXISTS (SELECT 1 FROM creature WHERE guid=11712103 AND id=1326 AND map=0 AND PhaseId='7434');

DROP TEMPORARY TABLE imposter_sloan_station;

COMMIT;
