-- Resolve Slow Fall on the actual seat before the native ejection and return.
START TRANSACTION;

SET @wings_old = EXISTS (SELECT 1 FROM creature_template WHERE entry=37139 AND AIName='SmartAI' AND VehicleId=490 AND ScriptName='')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=37139 AND source_type=0)=4
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=37139 AND source_type=0 AND
        (id,link,event_type,event_chance,event_flags,event_param1,event_param2,action_type,action_param1,action_param2,target_type) IN
        ((1,2,40,100,0,17,37139,85,12438,0,23),(2,3,61,100,0,0,0,11,68576,0,1),(3,0,61,100,0,0,0,41,2000,0,1)))=3
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=37139 AND SourceEntry=46598);

SET @wings_new = EXISTS (SELECT 1 FROM creature_template WHERE entry=37139 AND AIName='SmartAI' AND VehicleId=490
        AND ScriptName='npc_wings_of_steel')
    AND (SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=37139 AND source_type=0)=1
    AND (SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=37139 AND SourceEntry=46598)=1
    AND EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=37139 AND SourceEntry=46598 AND
        SourceId=0 AND ElseGroup=0 AND ConditionTypeOrReference=36 AND ConditionTarget=0 AND NegativeCondition=0
        AND ScriptName='condition_wings_of_steel_boarding');

SET @wings_guard = IF((@wings_old OR @wings_new)
    AND (SELECT COUNT(*) FROM npc_spellclick_spells WHERE npc_entry=37139)=1
    AND EXISTS (SELECT 1 FROM npc_spellclick_spells WHERE npc_entry=37139 AND spell_id=46598 AND cast_flags=1 AND user_type=0 AND add_npc_flag=1)
    AND NOT EXISTS (SELECT 1 FROM smart_scripts s JOIN creature c ON s.entryorguid=-c.guid WHERE c.id=37139 AND s.source_type=0)
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=37139 AND pointid BETWEEN 1 AND 17)=17
    AND (SELECT COUNT(*) FROM waypoints WHERE entry=37139)=17
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=37139 AND source_type=0 AND id=0 AND link=0
        AND event_type=27 AND event_chance=100 AND event_flags=0 AND event_param1=0 AND event_param2=0
        AND action_type=53 AND action_param1=1 AND action_param2=37139 AND action_param3=0 AND action_param4=0 AND target_type=1)
    AND EXISTS (SELECT 1 FROM creature WHERE id=37139 AND map=1 AND zoneId=16 AND areaId=4821)
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=37139)
    AND NOT EXISTS (SELECT 1 FROM vehicle_template_accessory WHERE EntryOrAura=37139)
    AND EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=68576 AND ScriptName='spell_the_lich_king_eject_all_passengers'),
    'DO 0', 'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''Wings of Steel source differs from verified data''');
PREPARE wings_guard FROM @wings_guard;
EXECUTE wings_guard;
DEALLOCATE PREPARE wings_guard;

UPDATE creature_template SET ScriptName='npc_wings_of_steel' WHERE entry=37139 AND @wings_old;
DELETE FROM smart_scripts WHERE entryorguid=37139 AND source_type=0 AND id IN(1,2,3) AND @wings_old;
INSERT INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 18,37139,46598,0,0,36,0,0,0,0,0,0,'condition_wings_of_steel_boarding','Living player may board Wings of Steel before landing' WHERE @wings_old;
COMMIT;
