-- Preserve the actual Brann flight and the Frosthold reunion.
START TRANSACTION;
UPDATE quest_template_addon SET PrevQuestID=12880 WHERE ID=12973 AND PrevQuestID=0;
UPDATE creature_template SET ScriptName='npc_bronzebeard_departure',gossip_menu_id=30134
WHERE entry=30382 AND AIName='SmartAI' AND ScriptName='' AND gossip_menu_id=0;
UPDATE creature_template SET ScriptName='npc_bronzebeard_aircraft'
WHERE entry=30134 AND AIName='SmartAI' AND ScriptName='';

-- Shared Brann stays available. A real accepted player's vehicle owns the route.
DELETE FROM smart_scripts
WHERE (entryorguid=30382 AND source_type=0 AND id=0 AND event_type=19 AND event_param1=12973 AND action_type=80 AND action_param1=3038200)
   OR (entryorguid=3038200 AND source_type=9 AND
       ((id=0 AND action_type=11 AND action_param1=56558) OR (id IN(1,3) AND action_type=41) OR (id=2 AND action_type=44 AND action_param1=3)));
DELETE FROM smart_scripts
WHERE entryorguid=30134 AND source_type=0 AND
    ((id=10 AND event_type=40 AND event_param1=42 AND action_type=11 AND action_param1=68576) OR
     (id=11 AND event_type=61 AND action_type=15 AND action_param1=12973) OR
     (id=12 AND event_type=61 AND action_type=85 AND action_param1=56675) OR
     (id=13 AND event_type=61 AND action_type=41 AND action_param1=1000) OR
     (id=16 AND event_type=63 AND action_type=44 AND action_param1=3));

-- The native installation path boards the pilot in seat 0. The quest click boards seat 1.
DELETE FROM npc_spellclick_spells WHERE npc_entry=30134 AND spell_id=43671 AND cast_flags=1 AND user_type=1;
INSERT INTO spell_script_names (spell_id,ScriptName) VALUES (56742,'spell_bronzebeard_reunion_credit');

INSERT INTO gossip_menu (MenuID,TextID) VALUES (30134,1);
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText) VALUES (30134,0,0,'I am ready to fly to Frosthold.');
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(15,30134,0,0,0,9,0,12973,0,0,0,0,'','Brann retry requires the accepted quest');

INSERT INTO creature_template_addon (entry,auras) VALUES (30382,'54500');
UPDATE creature_template_addon SET auras='54503' WHERE entry=30401 AND (auras IS NULL OR auras='');

INSERT INTO spell_area (spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status) VALUES
(56582,4431,12880,12973,0,0,0,0,2,1,74,9),
(54504,4428,12973,0,0,0,0,0,2,1,10,11),
(55782,4432,12973,0,0,0,0,0,2,1,74,11);
COMMIT;
