-- Khadgar opens the raid collection when The Final Assault is handed in at the paid dock.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (92213,39000);
UPDATE `quest_template_addon` SET `PrevQuestID`=37841 WHERE `ID`=39000 AND `PrevQuestID`=39024;

-- Khadgar's town hall copies use the same creature entry. Each faction has its own dock map.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(19,0,39000,0,0,6,0,469,0,0,0,'We Don''t Need No Library Card: Alliance'),
(19,0,39000,0,0,22,0,1473,0,0,0,'We Don''t Need No Library Card: Lunarfall Shipyard'),
(19,0,39000,0,1,6,0,67,0,0,0,'We Don''t Need No Library Card: Horde'),
(19,0,39000,0,1,22,0,1474,0,0,0,'We Don''t Need No Library Card: Frostwall Shipyard');

UPDATE `quest_template`
SET `LogTitle`='We Don''t Need No Library Card',
    `LogDescription`='Recover 33 Tomes of Chaos from the bosses of Hellfire Citadel.',
    `QuestDescription`='Gul''dan is gathering more warlocks to his cause. Take their Tomes of Chaos as you fight through Hellfire Citadel and bring the books back to me.',
    `QuestCompletionLog`='Bring the Tomes of Chaos to Archmage Khadgar at your shipyard.'
WHERE `ID`=39000 AND `LogTitle` IS NULL;
