START TRANSACTION;

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_riko_report'
WHERE `entry` = 55648 AND `ScriptName` = '' AND `AIName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_riko_report_gorrok'
WHERE `entry` = 55671 AND `VehicleId` = 1793 AND `ScriptName` = '' AND `AIName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_riko_report_statue'
WHERE `entry` = 55378 AND `ScriptName` = '' AND `AIName` = '';

UPDATE `creature_template` SET `ScriptName` = 'npc_jade_forest_riko_report_widow'
WHERE `entry` = 55381 AND `ScriptName` = '' AND `AIName` = '';

UPDATE `gameobject_template` SET `ScriptName` = 'go_jade_forest_riko_report_sign', `Data17` = 1
WHERE `entry` = 209615 AND `type` = 10 AND `Data10` = 103575 AND `ScriptName` = '' AND `AIName` = '';

COMMIT;
