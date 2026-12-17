-- Restore the two missing quest receivers at the recorded Twilight Highlands positions.
-- Use this branch's normal Twilight Highlands phase, matching the surrounding actors.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620003,45528,0,4922,5155,1,1,'',-3068.51,-3983.39,267.571,3.4383,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE id=45528 AND map=0)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620003);

INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620004,46413,0,4922,5563,1,1,'',-4400.85,-3894.24,283.287,4.71239,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE id=46413 AND map=0)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620004);

-- Reactivate Calen's pre-existing gossip completion for the two Warm Welcome quests.
UPDATE creature_template AS ct
SET ct.AIName='SmartAI'
WHERE ct.entry=45528 AND ct.AIName='' AND (ct.ScriptName IS NULL OR ct.ScriptName IN ('','0'))
  AND EXISTS (SELECT 1 FROM smart_scripts AS ss
              WHERE ss.entryorguid=45528 AND ss.source_type=0 AND ss.event_type=64
                AND ss.action_type=33 AND ss.action_param1=45708 AND ss.target_type=7);

-- Older world snapshots contain this same lone gossip row with a dangling link.
-- Retain any existing valid linked action if a customized database supplies it.
UPDATE smart_scripts AS gossip
LEFT JOIN smart_scripts AS linked
  ON linked.entryorguid=gossip.entryorguid AND linked.source_type=gossip.source_type
 AND linked.id=gossip.link AND linked.event_type=61
SET gossip.link=0
WHERE gossip.entryorguid=45528 AND gossip.source_type=0 AND gossip.id=0
  AND gossip.event_type=64 AND gossip.action_type=33 AND gossip.action_param1=45708
  AND gossip.link=1 AND linked.entryorguid IS NULL;
