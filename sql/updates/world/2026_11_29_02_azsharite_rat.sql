-- Keep the original dialogue and progress, with the actual boarded Rocketway Rat.
START TRANSACTION;

SET @rat_old = (SELECT COUNT(*) FROM creature_template WHERE entry IN(36297,36437) AND AIName='SmartAI' AND ScriptName='')=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36297 AND source_type=0
        AND (id,link,event_type,event_param1,event_param2,action_type,action_param1,target_type,target_param1,target_param2) IN
        ((4,5,62,10780,2,51,0,11,36437,5),(5,6,61,0,0,1,1,1,0,0),
         (6,7,61,0,0,28,68710,7,0,0),(7,8,61,0,0,11,68749,7,0,0)))=4
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36437 AND SourceEntry=46598
        AND ConditionTypeOrReference=1 AND ConditionValue1=68710)
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10780 AND SourceEntry=2 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14388 AND ScriptName='');

SET @rat_new = (SELECT COUNT(*) FROM creature_template WHERE AIName='SmartAI' AND
        (entry,ScriptName) IN((36297,'npc_azsharite_gormungan'),(36437,'npc_azsharite_rocketway_rat')))=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36297 AND source_type=0
        AND (id,link,event_type,event_param1,event_param2,action_type,action_param1,target_type) IN
        ((5,6,62,10780,2,1,1,1),(6,8,61,0,0,28,68710,7)))=2
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=36297 AND source_type=0 AND id IN(4,7))
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36437 AND SourceEntry=46598 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=1 AND ConditionTarget=0 AND ConditionValue1=68710 AND NegativeCondition=0)
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10780 AND SourceEntry=2 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14388 AND
        ScriptName='condition_azsharite_rider');

SET @rat_guard = IF((@rat_old OR @rat_new)
    AND EXISTS (SELECT 1 FROM creature WHERE guid=250495 AND id=36297 AND map=1 AND zoneId=16)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=36437 AND VehicleId=519)
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=36437 AND spell_id=46598 AND cast_flags=1 AND user_type=0 AND add_npc_flag=1)
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=36437 AND SourceEntry=46598 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14388 AND NegativeCondition=0)
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10780 AND SourceEntry=2 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=1 AND ConditionTarget=0 AND ConditionValue1=68710 AND NegativeCondition=0)
    AND (SELECT COUNT(*) FROM gossip_menu_option WHERE (MenuId,OptionID) IN((10780,0),(10780,1),(10780,2),(10786,0)))=4
    AND EXISTS (SELECT 1 FROM creature_queststarter WHERE id=36077 AND quest=14388)
    AND EXISTS (SELECT 1 FROM creature_questender WHERE id=36077 AND quest=14388)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=14388 AND ID=257358 AND Type=0 AND StorageIndex=0 AND ObjectID=36438 AND Amount=1)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36297 AND source_type=0 AND
        (id,link,event_type,event_param1,action_type,action_param1,target_type) IN
        ((0,1,62,10786,33,36333,7),(2,3,62,10780,33,36420,7),(8,9,61,0,33,36438,7),(9,0,61,0,72,0,7),
         (10,0,52,1,1,2,1)))=5
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry IN(36297,-250495,36437)),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Azsharite Experiment Number Two source differs from verified data''');
PREPARE rat_guard FROM @rat_guard;
EXECUTE rat_guard;
DEALLOCATE PREPARE rat_guard;

UPDATE creature_template SET ScriptName='npc_azsharite_gormungan' WHERE entry=36297 AND @rat_old;
UPDATE creature_template SET ScriptName='npc_azsharite_rocketway_rat' WHERE entry=36437 AND @rat_old;
UPDATE smart_scripts SET event_type=62,event_param1=10780,event_param2=2,comment='Mounted Squeak - Say text'
WHERE entryorguid=36297 AND source_type=0 AND id=5 AND @rat_old;
UPDATE smart_scripts SET link=8 WHERE entryorguid=36297 AND source_type=0 AND id=6 AND @rat_old;
DELETE FROM smart_scripts WHERE entryorguid=36297 AND source_type=0 AND id IN(4,7) AND @rat_old;
UPDATE conditions SET ScriptName='condition_azsharite_rider'
WHERE SourceTypeOrReferenceId=15 AND SourceGroup=10780 AND SourceEntry=2 AND SourceId=0 AND ElseGroup=0
    AND ConditionTypeOrReference=9 AND ConditionTarget=0 AND ConditionValue1=14388 AND @rat_old;
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 18,36437,46598,0,0,1,0,68710,0,0,0,0,'','Rocketway Rat spellclick requires Shrunkified' WHERE @rat_old;
COMMIT;
