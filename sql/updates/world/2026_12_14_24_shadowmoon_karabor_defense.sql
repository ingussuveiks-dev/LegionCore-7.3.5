-- Maraad's client flight selects LFG entry 818 and approaches safe location 4729.
UPDATE spell_target_position SET target_map=1277,target_position_x=997.31079,
 target_position_y=-2913.59033,target_position_z=99.335495,target_orientation=3.664
WHERE id=165484 AND target_map=1116;

-- The original courtyard acceptance replaces the imported instant exit.
DELETE FROM smart_scripts WHERE entryorguid=72413 AND source_type=0 AND
 event_type=19 AND event_param1=33256 AND id IN(0,1);
UPDATE creature_template SET ScriptName='npc_karabor_defense_akama' WHERE entry=72413 AND ScriptName='';

UPDATE creature_template SET ScriptName='npc_karabor_defense_enemy' WHERE entry IN(74715,75358) AND ScriptName='';
UPDATE creature SET MovementType=0 WHERE map=1277 AND guid=357555 AND id=74715;

INSERT INTO spell_script_names(spell_id,ScriptName) VALUES
(160909,'spell_karabor_kara_energy'),(161154,'spell_karabor_kara_defense'),
(161115,'spell_karabor_defense_scenes'),(173752,'spell_karabor_defense_scenes'),
(173681,'spell_karabor_defense_departure');
UPDATE spell_scene SET ScriptName='scene_karabor_defense'
WHERE ((MiscValue=864 AND SceneScriptPackageID=1017) OR (MiscValue=877 AND SceneScriptPackageID=1030))
AND ScriptName IS NULL;

-- The personal click retains Raindash as the caster and names the actual player as its target.
UPDATE npc_spellclick_spells SET cast_flags=2 WHERE npc_entry=80300 AND spell_id=173681 AND cast_flags=0;

-- A completed defense exposes the existing Yrel in Embaari for the return.
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
 ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6719,36,0,2,22,0,1116,0,0,0,0,'','Embaari defense return is on the world map'),
(23,6719,36,0,2,28,0,33256,0,0,0,0,'','Completed defense exposes Embaari Yrel');
