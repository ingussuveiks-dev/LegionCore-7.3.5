-- The native vehicle summon boards the caster. The Eagle Spirit script owns the flight and landing.
UPDATE creature_template
SET ScriptName = 'npc_mulgore_eagle_spirit'
WHERE entry = 36790 AND AIName = 'SmartAI' AND ScriptName = '';

DELETE FROM smart_scripts
WHERE entryorguid = 36790 AND source_type = 0 AND id = 0 AND link = 1 AND event_type = 54
  AND action_type = 86 AND action_param1 = 0;

DELETE FROM smart_scripts
WHERE entryorguid = 36790 AND source_type = 0 AND id = 1 AND event_type = 61
  AND action_type = 53 AND action_param2 = 36790 AND action_param4 = 24215;

-- Publish the native spell focus at Dyami's mesa.
UPDATE gameobject
SET spawntimesecs = 120
WHERE guid = 25658792 AND id = 201750 AND map = 1 AND zoneId = 6452 AND areaId = 4839 AND spawntimesecs = -3;
