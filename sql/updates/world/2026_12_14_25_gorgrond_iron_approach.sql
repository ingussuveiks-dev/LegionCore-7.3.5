-- Both outpost branches use the actual flight from the map's flight master.
DELETE FROM smart_scripts WHERE source_type=0 AND event_type=19 AND action_type=33 AND
 ((entryorguid=74594 AND event_param1 IN(36573,36574) AND action_param1=81055) OR
  (entryorguid=75127 AND event_param1 IN(36575,36576) AND action_param1=81074));

INSERT INTO instance_template (map,parent,script,allowMount,bonusChance)
VALUES (1402,1116,'instance_iron_approach',0,0)
ON DUPLICATE KEY UPDATE script='instance_iron_approach';

UPDATE creature_template SET ScriptName='npc_iron_approach_gossip'
WHERE entry IN(81055,81074,84700,85619,85620,86401) AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_iron_approach_mount'
WHERE entry IN(85890,85891) AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_iron_approach_combat'
WHERE entry IN(85571,85580,85636,85637,85641,85643,85644,85646,85653) AND ScriptName='';

-- Nisha's instance location matches WoD spawn 1009530 and the outdoor flight master.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation,npcflag)
VALUES (1009530,84700,1402,6721,7411,4096,'',8487.96,1546.84,79.2427,5.03208,1)
ON DUPLICATE KEY UPDATE guid=1009530;

INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(171589,'spell_iron_approach_flight'),(171593,'spell_iron_approach_flight'),
(172103,'spell_iron_approach_advance'),(172674,'spell_iron_approach_artifact')
ON DUPLICATE KEY UPDATE spell_id=spell_script_names.spell_id;
