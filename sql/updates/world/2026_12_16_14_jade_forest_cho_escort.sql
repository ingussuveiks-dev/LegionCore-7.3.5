START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_cho_escort_giver'
WHERE `entry` = 63217 AND `AIName` = '' AND `ScriptName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_cho_escort_receiver'
WHERE `entry` = 63307 AND `AIName` = '' AND `ScriptName` = '';

COMMIT;
