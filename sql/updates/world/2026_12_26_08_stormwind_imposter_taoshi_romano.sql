-- The Imposter (37689): place the phased Lord Tony Romano at his existing SI:7 station.
-- Preserve the ordinary rogue trainer in phase 7435 and use the original creature_action pair.
START TRANSACTION;

INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (11712101,111322,0,1519,8361,1,'7434',-8705.33,342.455,102.028,4.97419,180);

UPDATE creature_template
SET ScriptName='npc_stormwind_imposter_entrance_duel'
WHERE entry IN(111321,111322) AND ScriptName='';

-- This Taoshi has no waypoint path. The spar uses the native chase and home movement.
UPDATE creature c
SET c.MovementType=0
WHERE c.guid=11711849 AND c.id=111321 AND c.map=0 AND c.PhaseId='7434' AND c.MovementType=2
  AND NOT EXISTS (SELECT 1 FROM creature_addon a WHERE a.guid=c.guid AND a.path_id<>0)
  AND NOT EXISTS (SELECT 1 FROM waypoint_data w WHERE w.id IN(c.guid,c.id));

COMMIT;
