START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_pirate_accuracy_guide'
WHERE `entry` IN (40726,40727) AND `AIName`='' AND `ScriptName`='';

-- Use the native riverboat carrier and cannon seat types. Preserve the existing
-- two accessories and their captured offsets on the 40663 template.
UPDATE `creature_template` SET `VehicleId`=963,`ScriptName`='npc_pirate_accuracy_boat'
WHERE `entry`=40663 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=40663 AND `accessory_entry`=40743 AND `seat_id`=1)
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=40663 AND `accessory_entry`=40745 AND `seat_id`=2);

UPDATE `creature_template` SET `VehicleId`=1094
WHERE `entry`=40743 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature_template_spell` WHERE `entry`=40743 AND `spell`=75833);

-- creature_template_spell retains the ability catalogue, but the client
-- vehicle bar and native cast admission read the numbered spell slots.
UPDATE `creature_template` SET `spell1`=75833
WHERE `entry`=40743 AND `spell1`=0 AND `VehicleId`=1094 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature_template_spell` WHERE `entry`=40743 AND `spell`=75833);

-- Both guides launch at the same checked water point below the southern dock.
INSERT INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 75859,1,-6117.0,-3892.0,0.55,4.7
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id`=75859);

-- Retain the captured ejection X/Y and use the collision-supported dock as
-- the end of the Legion jump spline.
INSERT INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 76161,1,-6116.3,-3877.27,6.195,1.9366
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id`=76161);

COMMIT;
