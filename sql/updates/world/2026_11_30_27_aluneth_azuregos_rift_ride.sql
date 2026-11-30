-- Install only with the Release executable registering npc_azuregos_aluneth_rift_ride.
-- Put the Mage ride on Azuregos's last grounded approach point.
START TRANSACTION;

SET @aluneth_ride_original =
    EXISTS (SELECT 1 FROM creature_template WHERE entry=104546 AND VehicleId=4707 AND AIName='SmartAI'
        AND (ScriptName IS NULL OR ScriptName=''))
    AND EXISTS (SELECT 1 FROM waypoints WHERE entry=10674701 AND pointid=3
        AND ABS(position_x-4200.49)<0.01 AND ABS(position_y-7414.84)<0.01 AND ABS(position_z-262.636)<0.01)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=106747 AND source_type=0 AND id=24 AND link=25
        AND event_type=61 AND action_type=12 AND action_param1=104546 AND action_param2=8 AND target_type=8
        AND ABS(target_x-4197.23)<0.01 AND ABS(target_y-7408.31)<0.01 AND ABS(target_z-257.944)<0.01)
    AND EXISTS (SELECT 1 FROM smart_scripts WHERE entryorguid=104546 AND source_type=0 AND id=0
        AND event_type=73 AND action_type=62 AND action_param1=1583 AND target_type=7
        AND ABS(target_x-4226.59)<0.01 AND ABS(target_y-7140.15)<0.01 AND ABS(target_z-265.112)<0.01);

UPDATE smart_scripts
SET target_x=4200.49, target_y=7414.84, target_z=262.636,
    comment='Link - Summon the Mage Rift ride on Azuregos''s last waypoint'
WHERE entryorguid=106747 AND source_type=0 AND id=24 AND @aluneth_ride_original;

UPDATE creature_template
SET ScriptName='npc_azuregos_aluneth_rift_ride'
WHERE entry=104546 AND @aluneth_ride_original;

COMMIT;
