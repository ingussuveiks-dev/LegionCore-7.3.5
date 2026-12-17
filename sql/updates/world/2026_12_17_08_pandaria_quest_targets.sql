-- The original 31067 POI is above several floors. The Amber Vault's occupied chamber is at z=187.097.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,spawndist,MovementType)
SELECT 14620012,62843,870,6138,6347,1,1,'',1054,3318,187.097,1.15,120,6,1
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=870 AND id=62843)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620012);

-- The 31340 target is the interactable remains on the Skyrange. Preserve the earlier Sheepie variants.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs,npcflag,unit_flags)
SELECT 14620013,64391,870,5805,6064,1,1,'',-47,1493,366.174,3.8,120,1,537133058
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE map=870 AND id=64391)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620013);
INSERT IGNORE INTO creature_addon (guid,bytes1)
SELECT guid,7 FROM creature WHERE guid=14620013 AND id=64391 AND map=870;

-- Record the talk objective only when the player interacts with the exact corpse.
UPDATE smart_scripts
SET event_type=64, event_param1=0, event_param2=0, event_param3=0, event_param4=0,
    target_type=7, target_param1=0, comment='Sheepie - On gossip hello - Credit the inspecting player'
WHERE entryorguid=64391 AND source_type=0 AND id=0 AND event_type=1
  AND action_type=33 AND action_param1=64391 AND target_type=18;
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
 ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (22,1,64391,0,0,9,0,31340,0,0,0,0,'','Sheepie: require active Oh Sheepie before inspection');
