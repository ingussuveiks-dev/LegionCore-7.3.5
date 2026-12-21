-- Reuse the two recovery positions from Grabbit's existing Rear Gate script.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (146769000,35196,1,16,4745,2564.37,-4836.85,148.016,0.697,30),
       (146769001,35196,1,16,4745,2541.06,-4858.64,146.116,0.697,30);

UPDATE creature_template SET npcflag = npcflag | 16777216 WHERE entry = 35196;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (18,35196,66778,0,0,9,0,14155,0,0,0,0,'','Backup Shredder available during Arborcide'),
       (18,35196,66778,0,1,28,0,14155,0,0,0,0,'','Backup Shredder available through Arborcide turn-in');
