INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (92213,39003);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(19,0,39003,0,0,6,0,469,0,0,0,'Cooking the Books: Alliance'),
(19,0,39003,0,0,22,0,1473,0,0,0,'Cooking the Books: Lunarfall Shipyard'),
(19,0,39003,0,1,6,0,67,0,0,0,'Cooking the Books: Horde'),
(19,0,39003,0,1,22,0,1474,0,0,0,'Cooking the Books: Frostwall Shipyard');

UPDATE `quest_template`
SET `LogTitle`='Cooking the Books',
    `LogDescription`='Take the collected books to Cordana at Zangarra and confront her at the tower.',
    `QuestDescription`='The souls bound in these tomes need to be freed. Bring the books to Cordana at my tower in Zangarra and return to tell me what happened.',
    `QuestCompletionLog`='Report what happened at the tower to Archmage Khadgar.'
WHERE `ID`=39003 AND `LogTitle` IS NULL;

-- Preserve the three native credit entries, required counts and sequenced flags.
UPDATE `quest_objectives` SET `Description`='Travel to Zangarra' WHERE `ID`=278780 AND `QuestID`=39003 AND `ObjectID`=94052;
UPDATE `quest_objectives` SET `Description`='Give Books to Cordana' WHERE `ID`=278781 AND `QuestID`=39003 AND `ObjectID`=94053;
UPDATE `quest_objectives` SET `Description`='Confront Cordana' WHERE `ID`=278782 AND `QuestID`=39003 AND `ObjectID`=94054;

-- These original templates have no public world spawns. The tower service owns their private lifetimes.
UPDATE `creature_template` SET `minlevel`=100,`maxlevel`=100,`ScriptName`='npc_talador_cordana_library'
WHERE `entry`=94054 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_talador_library_tome' WHERE `entry`=94156 AND `ScriptName`='';
INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES
(10126,'at_talador_cooking_the_books'), (10193,'at_talador_cooking_the_books');
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (186481,'spell_talador_cordana_felblind');
