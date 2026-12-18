UPDATE `creature_template` SET `ScriptName` = 'npc_white_pawn_clue' WHERE `entry` IN (55155, 55167, 55168);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (55155, 55167, 55168) AND `spell_id` = 138055;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`, `add_npc_flag`) VALUES
  (55155, 138055, 1, 0, 1), (55167, 138055, 1, 0, 1), (55168, 138055, 1, 0, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (55155, 55167, 55168)
  AND `SourceEntry` = 138055 AND `ConditionTypeOrReference` = 9 AND `ConditionValue1` = 29555;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`,
                          `ConditionTarget`, `ConditionValue1`, `Comment`) VALUES
  (18, 55155, 138055, 9, 0, 29555, 'Fine Leather Journal requires the active White Pawn quest'),
  (18, 55167, 138055, 9, 0, 29555, 'Alliance Banner requires the active White Pawn quest'),
  (18, 55168, 138055, 9, 0, 29555, 'Alliance Bodyguard requires the active White Pawn quest');

UPDATE `quest_template` SET `ItemDrop1` = 73410, `ItemDropQuantity1` = 1, `ItemDrop2` = 89603, `ItemDropQuantity2` = 1 WHERE `ID` = 29555;
UPDATE `quest_template` SET `RewardNextQuest` = 29555 WHERE `ID` = 31745 AND `RewardNextQuest` = 0;
UPDATE `quest_template_addon` SET `PrevQuestID` = 31745 WHERE `ID` = 29555;
UPDATE `creature_loot_template` SET `Chance` = 100 WHERE `Entry` = 66148 AND `Item` = 89603 AND `QuestRequired` = 1;
