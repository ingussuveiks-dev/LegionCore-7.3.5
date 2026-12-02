-- Chillmaw's three Bombardiers fight independently after being ejected.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_icecrown_chillmaw'
WHERE `entry`=33687 AND `AIName`='SmartAI' AND `ScriptName`='';

UPDATE `vehicle_template_accessory` SET `minion`=0, `summontimer`=120000
WHERE `EntryOrAura`=33687 AND `accessory_entry`=33695 AND `seat_id` IN (0,1,2);

COMMIT;
