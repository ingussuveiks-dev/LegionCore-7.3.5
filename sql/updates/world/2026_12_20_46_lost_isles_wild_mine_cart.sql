-- Use the native Mine Cart cast chain instead of teleporting the accepted quest.
START TRANSACTION;
UPDATE creature_template SET AIName = '', ScriptName = 'npc_lost_isles_mine_cart_offer'
WHERE entry = 39341 AND AIName = 'SmartAI' AND ScriptName = '';
UPDATE creature_template SET ScriptName = 'npc_lost_isles_mine_cart'
WHERE entry = 39329 AND AIName = '' AND ScriptName = '' AND VehicleId = 0;
DELETE FROM smart_scripts
WHERE entryorguid = 39341 AND source_type = 0 AND id = 0 AND link = 0 AND event_type = 19 AND event_param1 = 25184
  AND action_type = 62 AND action_param1 = 648 AND target_type = 7
  AND ABS(target_x - 2359.14) < 0.01 AND ABS(target_y - 1930.9) < 0.01 AND ABS(target_z - 24.06) < 0.01
  AND EXISTS (SELECT 1 FROM creature_template WHERE entry = 39341 AND ScriptName = 'npc_lost_isles_mine_cart_offer' AND AIName = '');
INSERT IGNORE INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
VALUES (73746, 648, 2058.64, 1841.99, 139.985, 0.314159);
INSERT IGNORE INTO spell_script_names (spell_id, ScriptName) VALUES
    (73746, 'spell_lost_isles_summon_mine_cart'),
    (73755, 'spell_lost_isles_mine_cart_exit');
COMMIT;
