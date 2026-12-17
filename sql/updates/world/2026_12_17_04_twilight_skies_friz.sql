-- Friz is on the rocketway platform only in the Horde zeppelin story phase.
INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,PreloadMapID,VisibleMapID,UiWorldMapAreaID,flags,comment)
SELECT 16,20,0,'236',0,0,0,16,'Twilight Skies: Southern Rocketway Terminus'
WHERE NOT EXISTS (SELECT 1 FROM phase_definitions WHERE zoneId=16 AND entry=20);

INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
 ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 23,16,20,0, gates.branch, gates.kind,0,gates.value,0,0,gates.inverse,0,'','Twilight Skies: Horde departure phase'
FROM (
    SELECT 0 branch,6 kind,67 value,0 inverse UNION ALL SELECT 0,9,28849,0 UNION ALL SELECT 0,8,26388,1
    UNION ALL SELECT 1,6,67,0 UNION ALL SELECT 1,28,28849,0 UNION ALL SELECT 1,8,26388,1
    UNION ALL SELECT 2,6,67,0 UNION ALL SELECT 2,8,28849,0 UNION ALL SELECT 2,8,26388,1
    UNION ALL SELECT 3,6,67,0 UNION ALL SELECT 3,8,26372,0 UNION ALL SELECT 3,8,26388,1
) AS gates
WHERE EXISTS (SELECT 1 FROM phase_definitions WHERE zoneId=16 AND entry=20 AND phaseId='236'
              AND comment='Twilight Skies: Southern Rocketway Terminus');

INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620005,50367,1,16,4828,1,1,'236',2663.84,-6168.66,138.185,3.90954,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE id=50367 AND map=1)
  AND NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620005)
  AND EXISTS (SELECT 1 FROM phase_definitions WHERE zoneId=16 AND entry=20 AND phaseId='236'
              AND comment='Twilight Skies: Southern Rocketway Terminus');
