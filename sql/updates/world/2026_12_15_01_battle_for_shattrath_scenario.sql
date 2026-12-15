-- Keep this migration outside the updater until the matching runtime is ready.
INSERT INTO instance_template (map,parent,script,allowMount,bonusChance)
VALUES (1207,1116,'instance_battle_for_shattrath',1,0)
ON DUPLICATE KEY UPDATE parent=VALUES(parent),script=VALUES(script),allowMount=VALUES(allowMount),bonusChance=VALUES(bonusChance);

UPDATE scenario_data SET DifficultyID=12,LfgDungeonID=778 WHERE ScenarioID=331 AND MapID=1207;
UPDATE creature_template SET ScriptName='npc_shattrath_scenario_guide' WHERE entry IN (77192,77195);
UPDATE gameobject_template SET ScriptName='go_shattrath_talador_portal' WHERE entry=231620;

DELETE FROM spell_script_names WHERE spell_id=168261 AND ScriptName='spell_shattrath_marked_for_death';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (168261,'spell_shattrath_marked_for_death');
DELETE FROM spell_script_names WHERE spell_id=177698 AND ScriptName='spell_shattrath_killing_blow';
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (177698,'spell_shattrath_killing_blow');

DELETE FROM creature_text WHERE (CreatureID,GroupID,ID) IN
((77257,10,0),(77256,10,0),(77257,11,0),(77256,11,0),(77197,10,0),(77195,10,0),(77256,12,0),(77256,13,0),(77193,12,0));
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,MinTimer,MaxTimer,SpellID) VALUES
(77257,10,0,'',14,0,100,0,0,0,80406,0,0,0),(77256,10,0,'',14,0,100,0,0,0,80394,0,0,0),
(77257,11,0,'',14,0,100,0,0,0,80407,0,0,0),(77256,11,0,'',14,0,100,0,0,0,80395,0,0,0),
(77197,10,0,'',14,0,100,0,0,0,80410,0,0,0),(77195,10,0,'',14,0,100,0,0,0,80405,0,0,0),
(77256,12,0,'',14,0,100,0,0,0,85883,0,0,0),(77256,13,0,'',14,0,100,0,0,0,85879,0,0,0),
(77193,12,0,'',14,0,100,0,0,0,80392,0,0,0);

DELETE FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=86671 AND SourceEntry=173525 AND SourceId=0;
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment) VALUES
(18,86671,173525,0,0,22,0,1207,0,0,0,'Iron Star: Shattrath scenario map'),
(18,86671,173525,0,0,6,0,469,0,0,0,'Iron Star: Alliance player'),
(18,86671,173525,0,0,9,0,34099,0,0,0,'Iron Star: active Alliance quest'),
(18,86671,173525,0,0,44,0,331,1,0,0,'Iron Star: the Iron Star step'),
(18,86671,173525,0,0,36,0,0,0,0,0,'Iron Star: living player'),
(18,86671,173525,0,0,36,1,0,0,0,0,'Iron Star: living source actor'),
(18,86671,173525,0,0,35,0,1,5,4,0,'Iron Star: nearby source actor'),
(18,86671,173525,0,0,1,1,173525,0,0,1,'Iron Star: source actor has no active controller'),
(18,86671,173525,0,1,22,0,1207,0,0,0,'Iron Star: Shattrath scenario map'),
(18,86671,173525,0,1,6,0,67,0,0,0,'Iron Star: Horde player'),
(18,86671,173525,0,1,9,0,33731,0,0,0,'Iron Star: active Horde quest'),
(18,86671,173525,0,1,44,0,331,1,0,0,'Iron Star: the Iron Star step'),
(18,86671,173525,0,1,36,0,0,0,0,0,'Iron Star: living player'),
(18,86671,173525,0,1,36,1,0,0,0,0,'Iron Star: living source actor'),
(18,86671,173525,0,1,35,0,1,5,4,0,'Iron Star: nearby source actor'),
(18,86671,173525,0,1,1,1,173525,0,0,1,'Iron Star: source actor has no active controller'),
(18,86671,173525,0,2,22,0,1207,0,0,0,'Iron Star retry: Shattrath scenario map'),
(18,86671,173525,0,2,6,0,469,0,0,0,'Iron Star retry: Alliance player'),
(18,86671,173525,0,2,9,0,34099,0,0,0,'Iron Star retry: active Alliance quest'),
(18,86671,173525,0,2,44,0,331,2,0,0,'Iron Star retry: the Harbor step'),
(18,86671,173525,0,2,52,0,34947,0,0,1,'Iron Star retry: harbor has not been reached'),
(18,86671,173525,0,2,36,0,0,0,0,0,'Iron Star retry: living player'),
(18,86671,173525,0,2,36,1,0,0,0,0,'Iron Star retry: living source actor'),
(18,86671,173525,0,2,35,0,1,5,4,0,'Iron Star retry: nearby source actor'),
(18,86671,173525,0,2,1,1,173525,0,0,1,'Iron Star retry: source actor has no active controller'),
(18,86671,173525,0,3,22,0,1207,0,0,0,'Iron Star retry: Shattrath scenario map'),
(18,86671,173525,0,3,6,0,67,0,0,0,'Iron Star retry: Horde player'),
(18,86671,173525,0,3,9,0,33731,0,0,0,'Iron Star retry: active Horde quest'),
(18,86671,173525,0,3,44,0,331,2,0,0,'Iron Star retry: the Harbor step'),
(18,86671,173525,0,3,52,0,34947,0,0,1,'Iron Star retry: harbor has not been reached'),
(18,86671,173525,0,3,36,0,0,0,0,0,'Iron Star retry: living player'),
(18,86671,173525,0,3,36,1,0,0,0,0,'Iron Star retry: living source actor'),
(18,86671,173525,0,3,35,0,1,5,4,0,'Iron Star retry: nearby source actor'),
(18,86671,173525,0,3,1,1,173525,0,0,1,'Iron Star retry: source actor has no active controller');

DELETE FROM conditions WHERE SourceTypeOrReferenceId=13 AND SourceGroup=1 AND SourceEntry=177698 AND SourceId=0;
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment) VALUES
(13,1,177698,0,0,31,0,3,77257,0,0,'Killing Blow: Orgrim is the nearby target'),
(13,1,177698,0,0,36,0,0,0,0,0,'Killing Blow: Orgrim must be alive');
