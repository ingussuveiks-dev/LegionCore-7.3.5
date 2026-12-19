-- Empire's Fall uses the original Highmaul bosses. LootMode bits 1, 2, 4 and 16 are
-- Normal, Heroic, Mythic and Raid Finder. The shared corpse retains each raid member's receipt.
INSERT INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(79015,115288,0,0,100,1,23,0,1,1,'Empire''s Fall: Felbreaker''s Tome'),
(77428,115289,0,0,100,1,23,0,1,1,'Empire''s Fall: Sigil of the Sorcerer King')
ON DUPLICATE KEY UPDATE `Chance`=VALUES(`Chance`),`QuestRequired`=VALUES(`QuestRequired`),`LootMode`=VALUES(`LootMode`);

-- Legacy opens alongside Empire's Fall. The Scrying Game needs both rewarded quests.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceId`=0
  AND `ConditionTypeOrReference`=8 AND `ConditionTarget`=0 AND `NegativeCondition`=0
  AND ((`SourceEntry`=35998 AND ((`ElseGroup`=0 AND `ConditionValue1`=36004) OR (`ElseGroup`=1 AND `ConditionValue1`=39022)))
       OR (`SourceEntry`=36005 AND `ElseGroup`=0 AND `ConditionValue1` IN (35997,35998)));
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,35998,0,0,8,0,36004,0,0,0,0,'','Legacy of the Sorcerer Kings: Power Unleashed rewarded'),
(19,0,35998,0,1,8,0,39022,0,0,0,0,'','Legacy of the Sorcerer Kings: later Archmage handoff rewarded'),
(19,0,36005,0,0,8,0,35997,0,0,0,0,'','The Scrying Game: Empire''s Fall rewarded'),
(19,0,36005,0,0,8,0,35998,0,0,0,0,'','The Scrying Game: Legacy of the Sorcerer Kings rewarded');
