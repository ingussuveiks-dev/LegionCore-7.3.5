-- The Avatar of Terokk summons exactly one scoped vehicle for the active Bladefist Hold attempt.
UPDATE `spell_area` SET `quest_start` = 35896, `quest_start_status` = 8, `aura_spell` = 178403
WHERE `spell` = 167996 AND `area` = 7317 AND `quest_start` = 0 AND `aura_spell` = 0;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_terokk_arena_avatar' WHERE `entry` = 84017;
UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_terokk_arena_kargath' WHERE `entry` = 84053;
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 84053 AND `id` IN (0,1,2,3,4,5,6,7,8,10))
OR (`source_type` = 9 AND `entryorguid` = 8405300 AND `id` BETWEEN 0 AND 8);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
((167996, 'spell_terokk_arena_avatar'), (168287, 'spell_terokk_arena_finisher'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(167996, 'spell_terokk_arena_avatar'), (168287, 'spell_terokk_arena_finisher');
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,168287,0,0,31,0,3,84017,0,0,0,'','Kargath''s Kill selects a Terokk vehicle');
UPDATE `creature_text` SET `GroupID` = CASE `BroadcastTextId` WHEN 85629 THEN 0 WHEN 85630 THEN 1 ELSE 2 END
WHERE `CreatureID` = 84017 AND `GroupID` = 4 AND `BroadcastTextId` IN (85629,85630,85632);
