-- Gordal Mines: only the two attacker templates paired with injured miners.
UPDATE `creature_template` SET `ScriptName` = 'npc_talador_mine_attacker'
WHERE `entry` IN (78451, 78452) AND `ScriptName` = '' AND `AIName` = '';