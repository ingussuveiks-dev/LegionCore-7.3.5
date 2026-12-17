UPDATE creature_template SET ScriptName='npc_mo_better_shredder'
WHERE entry=46100 AND AIName='' AND ScriptName IN('','npc_mo_better_shredder');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (85897,'spell_mo_better_shredder_signal');

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,Comment)
VALUES (18,46100,85897,0,9,0,27622,0,0,0,'The salvage signal requires Mo Better Shredder'),
       (13,4,85897,0,31,0,3,46100,0,0,'The salvage signal dummy only targets wrecks');
