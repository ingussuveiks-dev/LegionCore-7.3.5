START TRANSACTION;

UPDATE creature_template SET ScriptName = 'npc_wod_brokyo'
WHERE entry = 83655 AND AIName = '' AND ScriptName = '';

UPDATE creature_template SET ScriptName = 'npc_wod_brokyo_possession'
WHERE entry = 83750 AND AIName = '' AND ScriptName = '';

COMMIT;
