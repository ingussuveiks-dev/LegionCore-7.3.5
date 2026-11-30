START TRANSACTION;

-- Reuse the native controlled cannon seat on the other existing accessory.
UPDATE `creature_template` SET `VehicleId`=1094,`spell1`=75849
WHERE `entry`=40745 AND `VehicleId`=0 AND `spell1`=0 AND `AIName`='' AND `ScriptName`=''
  AND EXISTS (SELECT 1 FROM `creature_template_spell` WHERE `entry`=40745 AND `spell`=75849)
  AND EXISTS (SELECT 1 FROM `vehicle_template_accessory` WHERE `EntryOrAura`=40663 AND `accessory_entry`=40745 AND `seat_id`=2);

-- A manual follow-up launch comes from the same southern dock.
INSERT INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT 75976,1,-6117.0,-3892.0,0.55,4.7
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `spell_target_position` WHERE `id`=75976);

-- The native five-yard impact selects rowboats. Server admission also
-- checks the original seat, personal boat, accepted attempt and actual target.
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 13,1,66728,0,0,31,0,3,40707,0,0,0,'','Fire Cannon impact selects Southsea Rowboat'
FROM DUAL WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=66728);

-- The dock handoff and questgiver recovery entries are alternate ways to
-- complete the same quest. Preserve the native NextQuestID OR for Quiet the Cannons.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=25542 WHERE `ID`=25542 AND `PrevQuestID`=25532 AND `ExclusiveGroup`=0;
UPDATE `quest_template_addon` SET `ExclusiveGroup`=25543 WHERE `ID`=25543 AND `PrevQuestID`=25533 AND `ExclusiveGroup`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=25532,`ExclusiveGroup`=25542
WHERE `ID`=25561 AND `PrevQuestID`=0 AND `ExclusiveGroup`=0;
UPDATE `quest_template_addon` SET `PrevQuestID`=25533,`ExclusiveGroup`=25543
WHERE `ID`=25562 AND `PrevQuestID`=0 AND `ExclusiveGroup`=0;

-- Align the old retry masks with the Legion faction quest offers.
UPDATE `quest_template` AS retry JOIN `quest_template` AS primary_quest ON primary_quest.`ID`=retry.`ID`-19
SET retry.`AllowableRaces`=primary_quest.`AllowableRaces`
WHERE (retry.`ID`=25561 AND retry.`AllowableRaces`=18875469)
   OR (retry.`ID`=25562 AND retry.`AllowableRaces`=18446744073709551615);

COMMIT;
