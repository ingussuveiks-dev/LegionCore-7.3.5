-- Elemental Power from a living Warp Aberration or Sundered Rumbler marked with the quest extractor.
START TRANSACTION;

UPDATE `quest_template` AS q
JOIN `quest_objectives` AS o ON o.`QuestID`=q.`ID` AND o.`ID`=260995 AND o.`Type`=1 AND o.`ObjectID`=28548 AND o.`Amount`=5
SET q.`ItemDrop1`=28548, q.`ItemDropQuantity1`=5
WHERE q.`ID`=10226 AND q.`StartItem`=28547 AND q.`ItemDrop1`=0 AND q.`ItemDropQuantity1`=0
    AND q.`ItemDrop2`=0 AND q.`ItemDrop3`=0 AND q.`ItemDrop4`=0;

UPDATE `gameobject_loot_template` AS l
JOIN `gameobject_template` AS g ON g.`entry`=183933 AND g.`type`=3 AND g.`Data1`=l.`Entry`
SET l.`Chance`=100
WHERE l.`Entry`=20046 AND l.`Item`=28548 AND l.`Reference`=0 AND l.`QuestRequired`=1 AND l.`LootMode`=1
    AND l.`GroupId`=0 AND l.`MinCount`=1 AND l.`MaxCount`=1 AND ABS(l.`Chance`-99.4931)<0.00005;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(34520, 'spell_elemental_power_extractor');

-- The native aura now owns the death callback. Keep both elementals' combat events.
DELETE FROM `smart_scripts`
WHERE `source_type`=0 AND `link`=0 AND `target_type`=1 AND
    ((`entryorguid`=18865 AND `id`=1) OR (`entryorguid`=18881 AND `id`=0)) AND
    `event_type`=8 AND `event_phase_mask`=0 AND `event_param1`=34520 AND `action_type`=22 AND `action_param1`=1;

DELETE FROM `smart_scripts`
WHERE `source_type`=0 AND `link`=0 AND `target_type`=1 AND
    ((`entryorguid`=18865 AND `id`=2) OR (`entryorguid`=18881 AND `id`=1)) AND
    `event_type`=6 AND `event_phase_mask`=1 AND `action_type`=11 AND `action_param1`=34525 AND `action_param2`=2;

COMMIT;
