-- Route this fable through its native rider and two scoped copies of the original scene actors.
START TRANSACTION;

SET @wolf_fable_ready = (SELECT COUNT(*) FROM creature_template WHERE
    (entry=39364 AND VehicleId=227 AND ((AIName='SmartAI' AND ScriptName='') OR (AIName='' AND ScriptName='npc_wolf_kodo_vehicle'))) OR
    (entry=39365 AND ((AIName='SmartAI' AND ScriptName='') OR (AIName='' AND ScriptName='npc_wolf_kodo_actors'))))=2
    AND (SELECT COUNT(*) FROM creature WHERE id=39365 AND map=1 AND guid IN(146730818,146730816))=2
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=39380 AND source_type=0 AND id=0 AND link=0
        AND event_type=62 AND event_param1=11209 AND event_param2=0 AND action_type=85
        AND action_param1=73840 AND target_type=7)
    AND EXISTS (SELECT 1 FROM quest_objectives WHERE QuestID=25205 AND Type=0 AND ObjectID=39365 AND Amount=1)
    AND EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuId=11209 AND OptionID=0);

SET @wolf_fable_guard = IF(@wolf_fable_ready, 'DO 0',
    'SIGNAL SQLSTATE ''45000'' SET MESSAGE_TEXT = ''The Wolf and The Kodo source differs from verified data''');
PREPARE wolf_fable_guard FROM @wolf_fable_guard;
EXECUTE wolf_fable_guard;
DEALLOCATE PREPARE wolf_fable_guard;

-- Keep the known legacy rows as a rollback reference. The scripted templates no longer load them.
UPDATE creature_template SET AIName='', ScriptName='npc_wolf_kodo_vehicle'
WHERE entry=39364 AND AIName='SmartAI' AND ScriptName='';
UPDATE creature_template SET AIName='', ScriptName='npc_wolf_kodo_actors'
WHERE entry=39365 AND AIName='SmartAI' AND ScriptName='';

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,
    ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,
    ErrorTextId,ScriptName,Comment)
SELECT 15,11209,0,0,0,9,0,25205,0,0,0,0,'','The Wolf and The Kodo - fable option requires an incomplete quest'
WHERE NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=11209 AND SourceEntry=0);
COMMIT;
