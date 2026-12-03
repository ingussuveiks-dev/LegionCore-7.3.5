DELETE FROM `spell_script_names`
 WHERE (`spell_id`, `ScriptName`) IN ((115344, 'spell_sunsong_ranch_till_and_plant'),
        (115347, 'spell_sunsong_ranch_till_and_plant'), (111108, 'spell_sunsong_ranch_water'), (115063, 'spell_sunsong_ranch_harvest'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
 (115344, 'spell_sunsong_ranch_till_and_plant'), (115347, 'spell_sunsong_ranch_till_and_plant'),
 (111108, 'spell_sunsong_ranch_water'), (115063, 'spell_sunsong_ranch_harvest');

DELETE FROM `spell_loot_template` WHERE `Entry` = 115063 AND `Item` = 80314 AND `Currency` = 0 AND `Reference` = 0;
INSERT INTO `spell_loot_template` (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
 VALUES (115063, 80314, 0, 0, 100, 1, 1, 0, 1, 1, 'Harvest EZ-Gro Green Cabbage - Sunsong Ranch tutorial');
