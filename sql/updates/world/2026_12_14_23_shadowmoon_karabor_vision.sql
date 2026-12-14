INSERT INTO instance_template (map,parent,script,allowMount,bonusChance)
VALUES (1277,1116,'instance_karabor_vision',0,0);

-- Client 26972 WorldSafeLocs 4729 and 4732 are different entrances to the same map.
INSERT INTO lfg_entrances (dungeonId,name,position_x,position_y,position_z,orientation) VALUES
(818,'Defense of Karabor',997.31079,-2913.59033,99.335495,3.664),
(819,'Fate of Karabor',579.52954,-3020.64233,69.495834,4.712389);

-- The two original instance populations differ only by their quest phase. Remove
-- the imported outdoor phase aliases inside 1277 before selecting a population.
UPDATE creature SET phaseId=CASE WHEN phaseId LIKE '% 3420 %' THEN '3420' ELSE '3460' END
WHERE map=1277 AND (phaseId LIKE '% 3420 %' OR phaseId LIKE '% 3460 %');
UPDATE gameobject SET PhaseId=CASE WHEN PhaseId LIKE '% 3420 %' THEN '3420' ELSE '3460' END
WHERE map=1277 AND (PhaseId LIKE '% 3420 %' OR PhaseId LIKE '% 3460 %');
UPDATE creature SET phaseId='3460' WHERE map=1277 AND id=75358 AND phaseId='';
UPDATE creature SET MovementType=0 WHERE map=1277 AND guid=356085 AND id=79560;

INSERT INTO phase_definitions (zoneId,entry,phasemask,phaseId,PreloadMapID,VisibleMapID,UiWorldMapAreaID,flags,comment) VALUES
(6719,101,0,'3420',0,0,0,16,'Karabor vision instance population'),
(6719,102,0,'3460',0,0,0,16,'Karabor defense instance population');

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
 ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(23,6719,100,0,0,22,0,1277,0,0,1,0,'','Shadowmoon outdoor baseline excludes instanced Karabor'),
(23,6719,101,0,0,22,0,1277,0,0,0,0,'','Karabor vision instance map'),
(23,6719,101,0,0,13,0,450,450,0,0,0,'','Karabor vision scenario selected'),
(23,6719,102,0,0,22,0,1277,0,0,0,0,'','Karabor defense instance map'),
(23,6719,102,0,0,13,0,450,449,0,0,0,'','Karabor defense scenario selected'),
(19,0,33059,0,0,8,0,33076,0,0,0,0,'','The vision is offered after The Clarity Elixir');

-- The rewarded Clarity Elixir alone opens the vision. Its negative exclusive
-- group still requires both branches for Fast Expansion.
UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=33059 AND PrevQuestID=33076;

UPDATE creature_template SET ScriptName='npc_karabor_vision_velen' WHERE entry=79522 AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_karabor_vision_krull',unit_flags=unit_flags|2 WHERE entry=79560 AND ScriptName='';
DELETE FROM spell_linked_spell WHERE spell_trigger=161135 AND spell_effect=161144 AND type=0;
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(161135,'spell_karabor_clarity_elixir'),(161144,'spell_karabor_epilogue');
UPDATE spell_scene SET ScriptName='scene_karabor_epilogue' WHERE SceneScriptPackageID=862 AND MiscValue=674 AND ScriptName IS NULL;
