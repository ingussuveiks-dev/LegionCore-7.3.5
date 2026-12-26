-- Restore the speaker of conversation 3179 at the existing upper SI:7 station.
START TRANSACTION;

INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (11712102,106075,0,1519,8361,1,'7434',-8702.29,340.641,108.377,4.92779,180);

-- Only this awake speaker overrides the template's Passed Out aura.
INSERT IGNORE INTO creature_addon (guid,auras)
SELECT guid,'' FROM creature WHERE guid=11712102 AND id=106075 AND map=0 AND PhaseId='7434';

UPDATE creature_template SET ScriptName='npc_stormwind_imposter_arthur'
WHERE entry=106075 AND AIName='' AND ScriptName='';

COMMIT;
