-- The 7.3.5 template already contains the Deepholm flight path and passenger map.
INSERT IGNORE INTO transports (guid,entry,name,ScriptName)
VALUES (27,204018,'Deepholm - Alliance Gunship','');

-- These are deck-relative coordinates. Use the same shared phase as the Deepholm story NPCs.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,equipment_id,
    position_x,position_y,position_z,orientation,spawntimesecs)
VALUES (354084,42684,747,5042,5358,1,1,'',1,48.7156,11.3266,40.5067,3.78736,120);

-- Visiting the gunship before the handoff does not unlock the investigations.
UPDATE quest_template_addon SET PrevQuestID=26247 WHERE ID IN(26248,26249) AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=26248 WHERE ID=26250 AND PrevQuestID=0;
