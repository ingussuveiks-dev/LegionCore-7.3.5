-- Both quest variants start by trying to free their captive at the native Ruins of Korja marker.
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,npcflag)
SELECT 14620016,58833,870,6134,6015,1,1,-1625,1844,-2.548,3.14,120,1
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620016 OR (id=58833 AND map=870));
INSERT INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,npcflag)
SELECT 14620017,58205,870,6134,6015,1,1,-1625,1840,-2.510,3.14,120,1
WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620017 OR (id=58205 AND map=870));

UPDATE creature_template SET ScriptName='npc_krasarang_korja_captive',gossip_menu_id=entry
WHERE entry IN (58205,58833) AND ScriptName='' AND gossip_menu_id=0;
UPDATE creature_template SET ScriptName='npc_krasarang_korja_brojai'
WHERE entry=58380 AND ScriptName='';
UPDATE creature_template_wdb SET KillCredit1=58224 WHERE Entry=58380 AND KillCredit1=0;

INSERT IGNORE INTO npc_text (ID,Probability0,BroadcastTextID0) VALUES (14620016,1,57629);
INSERT IGNORE INTO gossip_menu (MenuID,TextID) VALUES (58833,14620016),(58205,19122);
INSERT IGNORE INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionBroadcastTextID)
VALUES (58833,0,0,57630),(58205,0,0,57439);

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (15,58833,0,0,0,9,0,30359,0,0,0,0,'','Lyalia - require The Lord Reclaimer'),
    (15,58205,0,0,0,9,0,30174,0,0,0,0,'','Kor - require For Family'),
    (13,3,111242,0,0,31,0,3,58645,0,0,0,'','Revive Guardian - target the Ruined Guardian entry');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (111242,'spell_krasarang_korja_revive_guardian');
