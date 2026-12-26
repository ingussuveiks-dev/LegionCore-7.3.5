-- Use the Legion Renzik template at the existing upstairs station in the quest phase.
START TRANSACTION;

CREATE TEMPORARY TABLE imposter_renzik_station AS
SELECT map,zoneId,areaId,spawnMask,position_x,position_y,position_z,orientation,spawntimesecs
FROM creature WHERE guid=265996 AND id=6946 AND map=0 AND PhaseId='7435';

-- NON_ATTACKABLE and immune to players and NPCs. Retain the existing template flags.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,unit_flags)
SELECT 11712104,t.entry,s.map,s.zoneId,s.areaId,s.spawnMask,'7434',s.position_x,s.position_y,s.position_z,s.orientation,s.spawntimesecs,t.unit_flags | 770
FROM imposter_renzik_station s JOIN creature_template t ON t.entry=106040;

-- Only this spawn stands under the indefinite cosmetic Sap instead of the Dalaran addon.
INSERT IGNORE INTO creature_addon (guid,auras)
SELECT guid,'210539' FROM creature WHERE guid=11712104 AND id=106040 AND map=0 AND PhaseId='7434';

DROP TEMPORARY TABLE imposter_renzik_station;

COMMIT;
