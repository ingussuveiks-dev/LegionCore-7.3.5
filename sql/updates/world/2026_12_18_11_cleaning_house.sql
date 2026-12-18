UPDATE `creature_template` SET `ScriptName` = 'npc_cleaning_house_chen' WHERE `entry` = 56133;
UPDATE `creature_template` SET `ScriptName` = 'npc_cleaning_house_guide' WHERE `entry` IN (58027, 58028, 58029);
UPDATE `creature_template` SET `ScriptName` = 'npc_cleaning_house_boss' WHERE `entry` IN (58014, 58015, 58017);
UPDATE `creature_template` SET `ScriptName` = 'npc_cleaning_house_spirit' WHERE `entry` = 58253;
UPDATE `gameobject_template` SET `ScriptName` = 'go_cleaning_house_prop' WHERE `entry` IN (210230, 210231, 210232);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (109757, 109758, 109759, 109760) AND `ScriptName` = 'spell_cleaning_house_blackout';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
  (109757, 'spell_cleaning_house_blackout'), (109758, 'spell_cleaning_house_blackout'),
  (109759, 'spell_cleaning_house_blackout'), (109760, 'spell_cleaning_house_blackout');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` = 30078
  AND `ConditionTypeOrReference` = 8 AND `ConditionValue1` IN (30076, 30077) AND `ElseGroup` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionTypeOrReference`,
                          `ConditionTarget`, `ConditionValue1`, `Comment`)
VALUES (19, 0, 30078, 0, 8, 0, 30076, 'Cleaning House requires The Fanciest Water'),
       (19, 0, 30078, 0, 8, 0, 30077, 'Cleaning House requires Barrels, Man');

DELETE FROM `npc_text` WHERE `ID` IN (58026, 58027, 58028, 58029, 158027, 158028, 158029);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
  (58026, 1, 56981, 26972), (58027, 1, 56881, 26972), (58028, 1, 56883, 26972), (58029, 1, 56885, 26972),
  (158027, 1, 56794, 26972), (158028, 1, 56797, 26972), (158029, 1, 56813, 26972);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (58026, 58027, 58028, 58029) AND `OptionID` IN (0, 1);
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `VerifiedBuild`) VALUES
  (58026, 0, 0, '', 56980, 26972), (58027, 0, 0, '', 56888, 26972), (58028, 0, 0, '', 56889, 26972),
  (58029, 0, 0, '', 56890, 26972), (58027, 1, 0, 'Continue.', 0, 26972), (58028, 1, 0, 'Continue.', 0, 26972),
  (58029, 1, 0, 'Continue.', 0, 26972);
