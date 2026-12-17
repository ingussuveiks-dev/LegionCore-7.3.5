-- The original Fanny actor at the end of Glopgut Hollow's cave.
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs)
SELECT 14620018,48499,0,4922,5639,1,1,-3255,-4295,160.099,1.57,120
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620018 OR (id=48499 AND map=0));

UPDATE creature_template SET ScriptName='npc_glopgut_fanny'
WHERE entry=48499 AND ScriptName='';

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (19,0,28378,0,0,8,0,28377,0,0,0,0,'','Find Fanny - Rescue at Glopgut Hollow rewarded'),
    (19,0,28407,0,0,8,0,28378,0,0,0,0,'','The Bachelorette - Find Fanny rewarded'),
    (19,0,28407,0,0,8,0,28379,0,0,0,0,'','The Bachelorette - Ogre Bashin rewarded');
