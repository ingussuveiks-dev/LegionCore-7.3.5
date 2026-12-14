-- Keep the Steamscar gate at its captured position, scoped to each accepted quest.
UPDATE gameobject_template SET ScriptName='go_gorgrond_saberon_vines' WHERE entry=235381 AND ScriptName='';
DELETE FROM gameobject WHERE guid=117663 AND id=235381 AND map=1116;
UPDATE creature_template SET ScriptName='vehicle_gorgrond_saberon_shredder' WHERE entry=85275 AND ScriptName='';

INSERT IGNORE INTO spell_script_names(spell_id,ScriptName) VALUES
(170688,'spell_gorgrond_saberon_shredder'),(170026,'spell_gorgrond_saberon_request_cut'),(170025,'spell_gorgrond_saberon_cut');

INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(13,5,170025,0,0,31,0,5,235381,0,0,0,'','Shred the Strong Vine Barricade'),
(19,0,33663,0,0,8,0,33685,0,0,0,0,'','Saberon Horde - Ambassador to the Ancient rewarded'),
(19,0,33663,0,0,8,0,33689,0,0,0,0,'','Saberon Horde - Plant Pruning rewarded'),
(19,0,36439,0,0,8,0,36437,0,0,0,0,'','Saberon Alliance - Ambassador to the Ancient rewarded'),
(19,0,36439,0,0,8,0,36436,0,0,0,0,'','Saberon Alliance - Plant Pruning rewarded');
