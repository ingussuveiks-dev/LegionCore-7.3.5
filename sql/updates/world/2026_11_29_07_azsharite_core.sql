-- Bind the reactor's original goober event to its shared rail escort.
START TRANSACTION;

SET @core_original = EXISTS (SELECT 1 FROM gameobject_template WHERE entry=195683 AND ScriptName='')
    AND (SELECT COUNT(*) FROM creature_template WHERE entry IN(36958,393410) AND AIName='SmartAI' AND ScriptName='')=2
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36958 AND source_type=0)=10
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=393410 AND source_type=0)=6
    AND EXISTS (SELECT 1 FROM creature_template_addon WHERE entry=393410 AND auras='68380 68389')
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=393410 AND SourceEntry=46598)
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36958 AND source_type=0 AND
        (id,link,event_type,event_param1,event_param2,action_type,action_param1,target_type) IN
        ((3,4,40,1,36958,45,2,11),(4,0,61,0,0,80,3695800,1),(5,6,8,68283,0,28,52855,1),
         (6,0,61,0,0,1,2,1),(8,9,40,17,36958,33,36096,18),(9,0,61,0,0,41,0,1)))=6;

SET @core_repaired = EXISTS (SELECT 1 FROM gameobject_template WHERE entry=195683 AND ScriptName='go_azsharite_reactor_console')
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=36958 AND AIName='SmartAI' AND ScriptName='npc_azsharite_core_worker')
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=393410 AND AIName='SmartAI' AND ScriptName='npc_azsharite_core_cart')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36958 AND source_type=0)=4
    AND NOT EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=393410 AND source_type=0)
    AND EXISTS (SELECT 1 FROM creature_template_addon WHERE entry=393410 AND auras='')
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=393410 AND SourceEntry=46598)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=393410 AND SourceEntry=46598 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=31 AND ConditionTarget=0 AND ConditionValue1=3 AND
        ConditionValue2=36105 AND ConditionValue3=0 AND NegativeCondition=0 AND ScriptName='');

SET @core_guard = IF((@core_original OR @core_repaired)
    AND EXISTS (SELECT 1 FROM gameobject_template WHERE entry=195683 AND type=10 AND AIName=''
        AND Data0=93 AND Data1=14310 AND Data2=22314 AND Data3=15000 AND Data6=0 AND Data10=0 AND Data14=27700)
    AND EXISTS (SELECT 1 FROM gameobject WHERE guid=34713 AND id=195683 AND map=1 AND zoneId=16 AND areaId=4829)
    AND NOT EXISTS (SELECT 1 FROM event_scripts WHERE id=22314)
    AND NOT EXISTS (SELECT 1 FROM gameobject_scripts WHERE id=34713)
    AND (SELECT COUNT(*) FROM creature WHERE id=36958)=1
    AND EXISTS (SELECT 1 FROM creature WHERE guid=98279 AND id=36958 AND map=1 AND zoneId=16 AND areaId=4829)
    AND NOT EXISTS (SELECT 1 FROM creature WHERE id=393410)
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=393410 AND VehicleId=224)
    AND (SELECT COUNT(*) FROM npc_spellclick_spells WHERE npc_entry=393410)=1
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=393410 AND spell_id=46598 AND cast_flags=1 AND user_type=0)
    AND EXISTS (SELECT 1 FROM vehicle_template_accessory WHERE EntryOrAura=393410 AND accessory_entry=36105 AND seat_id=0 AND minion=1)
    AND EXISTS (SELECT 1 FROM creature_template_addon WHERE entry=36105 AND auras='68380 68389')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=36958 AND source_type=0 AND
        (id,link,event_type,event_param1,event_param2,action_type,action_param1,action_param2) IN
        ((0,0,38,1,1,1,0,2000),(1,0,52,0,36958,1,1,1000),(2,0,52,1,36958,53,0,36958),(7,0,40,16,36958,45,3,1)))=4
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=36958 AND pointid BETWEEN 1 AND 17)=17
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=393410 AND pointid BETWEEN 1 AND 16)=16
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=267623 AND QuestID=14310 AND Type=0 AND StorageIndex=0 AND ObjectID=36096 AND Amount=1)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE ID=267624 AND QuestID=14310 AND Type=1 AND StorageIndex=1 AND ObjectID=49132 AND Amount=1),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Azsharite Core escort differs from the verified route''');
PREPARE core_guard FROM @core_guard;
EXECUTE core_guard;
DEALLOCATE PREPARE core_guard;

UPDATE gameobject_template SET ScriptName='go_azsharite_reactor_console' WHERE entry=195683 AND @core_original;
UPDATE creature_template SET ScriptName='npc_azsharite_core_worker' WHERE entry=36958 AND @core_original;
UPDATE creature_template SET ScriptName='npc_azsharite_core_cart' WHERE entry=393410 AND @core_original;
UPDATE creature_template_addon SET auras='' WHERE entry=393410 AND @core_original;
DELETE FROM smart_scripts WHERE entryorguid=36958 AND source_type=0 AND id IN(3,4,5,6,8,9) AND @core_original;
DELETE FROM smart_scripts WHERE entryorguid=393410 AND source_type=0 AND @core_original;
-- The accessory loader requires a spellclick row. Reserve the seat for its actual payload.
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 18,393410,46598,0,0,31,0,3,36105,0,0,0,'','Azsharite Core cart seat belongs to its NPC payload'
WHERE @core_original;

COMMIT;
