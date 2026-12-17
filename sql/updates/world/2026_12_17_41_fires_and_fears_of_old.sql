-- Restore the Rikkitun offer with matching Lya variant 63055. Brewgarden Lya still receives the quest.
UPDATE quest_template_addon SET PrevQuestID=31084 WHERE ID=31085 AND PrevQuestID=0;
INSERT IGNORE INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,modelid,position_x,position_y,position_z,orientation,spawntimesecs,npcflag)
VALUES (92031085,63055,870,6138,6336,1,1,42614,803.0,4091.0,211.69,3.8,600,2);
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (63055,31085);
DELETE FROM creature_queststarter WHERE id=62667 AND quest=31085
    AND EXISTS (SELECT 1 FROM creature WHERE guid=92031085 AND id=63055);

UPDATE creature_template SET ScriptName='npc_hibernal_chamber'
WHERE ((entry IN (36912,62773,62778,63102,63103,63104) AND AIName='SmartAI') OR (entry=63055 AND AIName=''))
  AND ScriptName IN ('','npc_hibernal_chamber');
UPDATE gameobject_template SET ScriptName='go_hibernal_landslide'
WHERE entry=212738 AND type=0 AND Data1=2056 AND ScriptName IN ('','go_hibernal_landslide');
INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (123220,'spell_hibernal_mind_control'),(123226,'spell_hibernal_ruining_fork'),(123270,'spell_hibernal_incantation');

UPDATE creature_text SET BroadcastTextID=62576 WHERE CreatureID=62773 AND GroupID=2 AND ID=0 AND BroadcastTextID=0;
UPDATE creature_text SET BroadcastTextID=62569 WHERE CreatureID=62778 AND GroupID=4 AND ID=0 AND BroadcastTextID=0;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (13,1,123220,0,0,31,0,3,62778,0,0,0,'','Iyyokuk channels toward Mama Stormstout'),
       (13,1,123226,0,0,31,0,3,62773,0,0,0,'','Ruining Fork targets Iyyokuk the Lucid');
