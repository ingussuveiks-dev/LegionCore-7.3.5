START TRANSACTION;

-- Keep the Lich King's Spirit Bomb attached to its original raid script.
-- Marley's flight uses its original wing explosions 73587 and 73588.
UPDATE `creature_template` SET `ScriptName`='npc_spirit_bomb'
WHERE `entry`=39189 AND `AIName`='' AND `ScriptName`='npc_marley_spirit_bomb';

COMMIT;
