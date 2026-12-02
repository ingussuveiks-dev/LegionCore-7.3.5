-- Thorim waits at the Terrace after the Thunderfall meeting.
START TRANSACTION;
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,curhealth) VALUES
(480397,30295,571,67,4446,1,1,7762.389,-2159.516,1233.409,1.53589,300,1);

UPDATE creature_template SET gossip_menu_id=10109 WHERE entry=30295 AND gossip_menu_id=0;
INSERT INTO creature_template_addon (entry,auras) VALUES (30295,'54500');

-- Preserve the original invisibility pair through the turn-in and return visits.
INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status) VALUES
(54502,4446,13057,0,0,0,0,0,2,1,74,11);

-- Both assignments follow the introduction. The Reckoning needs both assignments.
UPDATE quest_template_addon SET PrevQuestID=13057,ExclusiveGroup=-13035
WHERE ID IN(13005,13035) AND PrevQuestID=0 AND ExclusiveGroup=0;
UPDATE quest_template_addon SET PrevQuestID=13035 WHERE ID=13047 AND PrevQuestID=0;
COMMIT;
