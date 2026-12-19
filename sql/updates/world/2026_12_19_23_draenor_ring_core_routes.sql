-- The original preparation quests share the same two ring prologue handoffs.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceId`=0
  AND `ConditionTypeOrReference`=8 AND `ConditionTarget`=0 AND `NegativeCondition`=0
  AND ((`SourceEntry` IN (35990,35991,35992,36158) AND ((`ElseGroup`=0 AND `ConditionValue1`=35989) OR (`ElseGroup`=1 AND `ConditionValue1`=39019)))
       OR (`ElseGroup`=0 AND `SourceEntry`=35993 AND `ConditionValue1` IN (35990,35991,35992))
       OR (`ElseGroup`=0 AND `SourceEntry`=35994 AND `ConditionValue1` IN (35993,36158)));

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(19,0,35990,0,0,8,0,35989,0,0,0,0,'','Core of Flame: Khadgar''s Task rewarded'),
(19,0,35990,0,1,8,0,39019,0,0,0,0,'','Core of Flame: later Archmage handoff rewarded'),
(19,0,35991,0,0,8,0,35989,0,0,0,0,'','Core of Iron: Khadgar''s Task rewarded'),
(19,0,35991,0,1,8,0,39019,0,0,0,0,'','Core of Iron: later Archmage handoff rewarded'),
(19,0,35992,0,0,8,0,35989,0,0,0,0,'','Core of Life: Khadgar''s Task rewarded'),
(19,0,35992,0,1,8,0,39019,0,0,0,0,'','Core of Life: later Archmage handoff rewarded'),
(19,0,36158,0,0,8,0,35989,0,0,0,0,'','Draenor''s Secret Power: Khadgar''s Task rewarded'),
(19,0,36158,0,1,8,0,39019,0,0,0,0,'','Draenor''s Secret Power: later Archmage handoff rewarded'),
(19,0,35993,0,0,8,0,35990,0,0,0,0,'','Tackling Teron''gor: Core of Flame rewarded'),
(19,0,35993,0,0,8,0,35991,0,0,0,0,'','Tackling Teron''gor: Core of Iron rewarded'),
(19,0,35993,0,0,8,0,35992,0,0,0,0,'','Tackling Teron''gor: Core of Life rewarded'),
(19,0,35994,0,0,8,0,35993,0,0,0,0,'','Eyes of the Archmage: Tackling Teron''gor rewarded'),
(19,0,35994,0,0,8,0,36158,0,0,0,0,'','Eyes of the Archmage: Draenor''s Secret Power rewarded');

-- Engine Access is clickable for the quest in Heroic and unscaled Mythic Grimrail Depot.
UPDATE `gameobject` SET `spawnMask`=8388612
WHERE `guid`=25700051 AND `id`=233775 AND `map`=1208 AND `spawnMask`=8388870;
UPDATE `gameobject_loot_template` SET `LootMode`=6
WHERE `Entry`=233775 AND `Item`=114107 AND `Currency`=0 AND `Reference`=0 AND `Chance`=100
  AND `QuestRequired`=1 AND `LootMode`=1 AND `GroupId`=0 AND `MinCount`=1 AND `MaxCount`=1;
