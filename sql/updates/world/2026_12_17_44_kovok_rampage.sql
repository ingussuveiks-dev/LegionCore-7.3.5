-- Kovok's original click condition, vehicle seats and three combat actions remain in their native data.
UPDATE creature_template SET ScriptName='npc_kovok_rampage'
WHERE entry=64834 AND VehicleId=206 AND spell1=126742 AND ScriptName IN('','npc_kovok_rampage');

INSERT IGNORE INTO spell_target_position
    (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation)
VALUES (131780,870,-62.04,3418.06,104.078,1.57);

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (131780,'spell_kovok_rampage_mount'),(126742,'spell_kovok_poison'),
       (129948,'spell_kovok_slam'),(126747,'spell_kovok_slice');

-- The acceptance condition applies to offers and leaves active quests and turn-in alone.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (19,0,31808,0,0,22,0,870,0,0,0,0,'condition_klaxxi_vehicle_daily','Rampage and Dark Skies rotate after Xaril is unlocked'),
       (19,0,31216,0,0,22,0,870,0,0,0,0,'condition_klaxxi_vehicle_daily','Dark Skies shares the Klaxxi vehicle daily');
