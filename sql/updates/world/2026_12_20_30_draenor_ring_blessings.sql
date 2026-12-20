-- Both legendary ring routes follow the rewarded chart and Cordana investigations.
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (92213,37839),(92213,37840);

DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceGroup=0 AND SourceEntry IN(37839,37840) AND SourceId=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES
(19,0,37839,0,0,6,0,469,0,0,0,'','Light Be With You requires Alliance'),
(19,0,37839,0,0,8,0,39697,0,0,0,'','Light Be With You requires Master vs. Commander'),
(19,0,37839,0,0,8,0,39003,0,0,0,'','Light Be With You requires Cooking the Books'),
(19,0,37840,0,0,6,0,67,0,0,0,'','Draenor''s Blessing requires Horde'),
(19,0,37840,0,0,8,0,39697,0,0,0,'','Draenor''s Blessing requires Master vs. Commander'),
(19,0,37840,0,0,8,0,39003,0,0,0,'','Draenor''s Blessing requires Cooking the Books');

-- Place the original speakers and receivers at the scene anchors from the native client.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(25394251,91913,1116,6719,6945,1,1,'',88.30,-2751.52,62.5327,3.98,120),
(25394252,82070,1116,6755,7280,1,1,'',4195.46,5228.73,65.5341,2.542,120),
(25394253,92213,1116,6755,7280,1,1,'',4194.34,5232.36,65.5341,2.85,120),
(25394254,92213,1116,6719,6945,1,1,'',87.35,-2748.28,62.5327,4.45,120);
UPDATE creature_template SET ScriptName='npc_draenor_ring_blessing' WHERE entry IN (91913,82070) AND ScriptName='';
UPDATE creature SET npcflag=3 WHERE guid IN(25394251,25394252);

-- Retain all original scene identifiers and use the native terminal spells for credit.
UPDATE spell_scene SET ScriptName='scene_draenor_ring_blessing' WHERE MiscValue=1004 AND SceneScriptPackageID=1409;
INSERT IGNORE INTO spell_scene (SceneScriptPackageID,MiscValue,PlaybackFlags,CustomDuration,ScriptName,comment) VALUES
(1412,1006,16,0,NULL,'Throne of the Elements crowd'),
(1413,1007,16,0,'scene_draenor_ring_blessing','Draenor''s Blessing ceremony');

UPDATE quest_template q
JOIN quest_template_locale l ON l.ID=q.ID AND l.locale='enUS'
SET q.LogTitle=COALESCE(NULLIF(q.LogTitle,''),l.LogTitle),
    q.LogDescription=COALESCE(NULLIF(q.LogDescription,''),l.LogDescription),
    q.QuestDescription=COALESCE(NULLIF(q.QuestDescription,''),l.QuestDescription)
WHERE q.ID IN(37839,37840) AND l.LogTitle<>'';

-- Both quests retain their native class-filtered reward packages 17891 and 17892.
UPDATE quest_template SET RewardNextQuest=39004 WHERE ID IN(37839,37840);
