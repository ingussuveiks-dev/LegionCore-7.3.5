-- Keep the native quest relations on Archmage Khadgar 84702.
-- The crossroads copies use the original Nagrand actor entries and personal visibility.
UPDATE `creature_template` SET `ScriptName`='npc_nagrand_kairozdormu_crossroads'
WHERE `entry` IN (84702,84708) AND `AIName`='' AND `ScriptName`='';
