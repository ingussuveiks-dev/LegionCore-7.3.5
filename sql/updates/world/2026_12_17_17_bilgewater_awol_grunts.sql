-- Retain the original spell-click and Overdoing It aura. Bind the missing server behavior.
UPDATE creature_template SET ScriptName='npc_bilgewater_awol_grunt'
WHERE entry=42646 AND AIName='' AND ScriptName='';

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (80017,'spell_bilgewater_chewing_out');

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (18,42646,80017,0,0,9,0,26374,0,0,0,0,'condition_bilgewater_awol_grunt','Chewing Out - active quest and available Bilgewater grunt');
