-- Recover the native fall and illusion using the matching Azshara refuge terrain.
-- XY comes from the historical arrival pin. Z is 16 yards above the 26972 ground.
INSERT INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
VALUES (68744, 1, 3880.634, -4903.216, 162.626, 5.9)
ON DUPLICATE KEY UPDATE target_map=1, target_position_x=3880.634, target_position_y=-4903.216,
    target_position_z=162.626, target_orientation=5.9;

UPDATE gameobject_template SET ScriptName='go_azshara_ambitious_reach'
WHERE entry=196474 AND type=10 AND Data10=69814 AND ScriptName IN ('','go_azshara_ambitious_reach');

UPDATE creature_template SET ScriptName='npc_azshara_refuge_anara'
WHERE entry=37040 AND gossip_menu_id=83 AND ScriptName IN ('','npc_azshara_refuge_anara');

-- A living visitor selects ordinary conversation using the existing localized label.
INSERT IGNORE INTO gossip_menu_option
    (MenuID, OptionID, OptionNpc, OptionText, OptionBroadcastTextID, ActionMenuID, ActionPoiID,
     BoxCoded, BoxMoney, BoxText, BoxBroadcastTextID, VerifiedBuild)
VALUES (37040, 0, 0, 'Return me to life.', 2547, 0, 0, 0, 0, '', 0, 0);

UPDATE creature_template SET ScriptName='npc_azshara_refuge_azuregos'
WHERE entry=36436 AND AIName='SmartAI' AND ScriptName IN ('','npc_azshara_refuge_azuregos');
UPDATE creature_template SET ScriptName='npc_azshara_refuge_body'
WHERE entry=37053 AND ScriptName IN ('','npc_azshara_refuge_body');

-- Phase 171 is applied by 69812 itself. Real graveyards are outside this refuge.
UPDATE creature SET PhaseId='171', phaseMask=4
WHERE map=1 AND ((guid=250501 AND id=36436) OR (guid=146771564 AND id=37040));
UPDATE creature_template_addon SET auras='10848'
WHERE entry IN(36436,37040) AND auras='9036 10848';

-- The two objective-free quest events are handled by the scoped Azuregos AI.
DELETE FROM smart_scripts WHERE entryorguid=36436 AND source_type=0 AND action_type=15
    AND ((id=0 AND event_type=60 AND action_param1=14389) OR
        (id=1 AND event_type=62 AND event_param1=36877 AND action_param1=14390));

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition, Comment)
VALUES (15,36436,0,0,0,1,0,69812,0,0,0,'Azuregos conversation requires the refuge illusion'),
       (15,36436,0,0,0,9,0,14390,0,0,0,'Azuregos conversation requires active Easy is Boring');

DELETE FROM spell_script_names
WHERE (spell_id,ScriptName) IN ((68744,'spell_azshara_fall_to_refuge'),(69812,'spell_azshara_spirit_refuge'),
    (69825,'spell_azshara_leave_spirit_refuge'));
INSERT INTO spell_script_names (spell_id, ScriptName)
VALUES (68744,'spell_azshara_fall_to_refuge'),(69812,'spell_azshara_spirit_refuge'),
    (69825,'spell_azshara_leave_spirit_refuge');

INSERT IGNORE INTO spell_area
    (spell, area, quest_start, quest_end, aura_spell, racemask, classmask, active_event, gender, autocast,
     quest_start_status, quest_end_status)
VALUES (69812,1224,0,0,0,0,0,0,2,0,0,0);
