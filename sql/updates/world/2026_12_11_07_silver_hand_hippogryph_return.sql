START TRANSACTION;

UPDATE `creature_template` AS `ride`
SET `ride`.`ScriptName` = 'npc_silver_hand_hippogryph'
WHERE `ride`.`entry` = 106833 AND `ride`.`VehicleId` = 4726
  AND `ride`.`AIName` = '' AND `ride`.`ScriptName` = '';

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
     `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
     `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT 18, 106421, 211980, 0, 0, 9, 0, 42120, 0, 0, 0, 0, 'condition_silver_hand_board_hippogryph',
       'The Silver Hand: the owner can board the camp hippogryph after the finale'
WHERE EXISTS (SELECT 1 FROM `npc_spellclick_spells`
              WHERE `npc_entry` = 106421 AND `spell_id` = 211980 AND `cast_flags` = 1 AND `user_type` = 0)
  AND NOT EXISTS (SELECT 1 FROM `conditions`
                  WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 106421 AND `SourceEntry` = 211980);

-- Retire the automatic return only with the native click and the new ride binding in place.
DELETE FROM `spell_linked_spell`
WHERE `spell_trigger` = -211862 AND `spell_effect` = 210360 AND `type` = 0
  AND `caster` = 0 AND `target` = 0 AND `actiontype` = 0 AND `removeMask` = 0 AND `comment` = 'Pal art'
  AND EXISTS (SELECT 1 FROM `creature_template`
              WHERE `entry` = 106833 AND `VehicleId` = 4726 AND `ScriptName` = 'npc_silver_hand_hippogryph')
  AND EXISTS (SELECT 1 FROM `npc_spellclick_spells`
              WHERE `npc_entry` = 106421 AND `spell_id` = 211980 AND `cast_flags` = 1 AND `user_type` = 0)
  AND EXISTS (SELECT 1 FROM `conditions`
              WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 106421 AND `SourceEntry` = 211980
                AND `ScriptName` = 'condition_silver_hand_board_hippogryph');

COMMIT;
