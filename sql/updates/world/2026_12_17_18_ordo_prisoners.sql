-- Restore the Fire Camp Ordo prisoners from the Pandaria spawn archive.
-- Three heights use the actual Legion floor at the archived horizontal positions.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,
    position_x,position_y,position_z,orientation,spawntimesecs)
VALUES
    (508907,60038,870,5841,6124,1,1,'',2263.57,1736.26,493.822,2.14839,60),
    (508908,60038,870,5841,6124,1,1,'',2240.83,1749.09,493.843,4.78733,60),
    (508911,60038,870,5841,6124,1,1,'',2330.49,1735.45,508.161,4.78733,60),
    (508912,60038,870,5841,6124,1,1,'',2355.53,1697.90,504.435,2.14839,60),
    (508913,60038,870,5841,6124,1,1,'',2313.36,1638.73,507.917,2.91180,60),
    (508914,60038,870,5841,6124,1,1,'',2288.76,1610.28,506.097,2.91180,60),
    (508915,60038,870,5841,6124,1,1,'',2276.73,1772.56,498.104,3.80401,60),
    (508916,60038,870,5841,6124,1,1,'',2355.82,1740.60,508.626,3.50832,60),
    (508918,60038,870,5841,6124,1,1,'',2274.67,1873.92,497.433,3.96501,60),
    (508919,60038,870,5841,6124,1,1,'',2255.16,1835.91,497.248,1.75333,60),
    (508920,60038,870,5841,6124,1,1,'',2263.72,1835.58,497.525,0.292493,60);

UPDATE creature_template SET AIName='SmartAI' WHERE entry=60038 AND AIName='' AND ScriptName='';

-- Release once from the native click spell. Only the successful actor leaves and respawns.
INSERT IGNORE INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_flags,event_param1,
    action_type,action_param1,action_param2,target_type,comment)
VALUES
    (60038,0,0,1,8,100,1,115540,83,16777216,0,1,'Pandaren Prisoner - On release spell - Remove spell-click'),
    (60038,0,1,2,61,100,0,0,33,60038,0,7,'Pandaren Prisoner - On link - Credit rescuer and eligible group'),
    (60038,0,2,3,61,100,0,0,28,115533,0,1,'Pandaren Prisoner - On link - Remove ball and chain'),
    (60038,0,3,0,61,100,0,0,41,3000,0,1,'Pandaren Prisoner - On link - Leave captivity'),
    (60038,0,4,5,11,100,0,0,82,16777216,0,1,'Pandaren Prisoner - On respawn - Restore spell-click'),
    (60038,0,5,0,61,100,0,0,75,115533,0,1,'Pandaren Prisoner - On link - Restore ball and chain');

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (18,60038,115540,0,0,9,0,30650,0,0,0,0,'','Pandaren Prisoner - Active Alliance rescue'),
    (18,60038,115540,0,1,9,0,30655,0,0,0,0,'','Pandaren Prisoner - Active Horde rescue'),
    (22,1,60038,0,0,9,0,30650,0,0,0,0,'','Pandaren Prisoner - Release by eligible Alliance player'),
    (22,1,60038,0,1,9,0,30655,0,0,0,0,'','Pandaren Prisoner - Release by eligible Horde player');
