-- The original Windward Isle aura maintains the chosen companion for the accepted daily.
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_start_status`, `quest_end`, `quest_end_status`, `autocast`)
VALUES (110457, 6012, 30156, 8, 0, 0, 1)
ON DUPLICATE KEY UPDATE `quest_start_status` = 8, `autocast` = 1;

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN
    ((110457, 'spell_arboretum_feeding_companion'), (110455, 'spell_arboretum_feed_hatchling'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (110457, 'spell_arboretum_feeding_companion'),
    (110455, 'spell_arboretum_feed_hatchling');

-- The yearling's quest-only scraps are used by the original five-scrap conversion.
UPDATE `quest_template` SET `ItemDrop1` = 79028, `ItemDropQuantity1` = 30
WHERE `ID` = 30156 AND `ItemDrop1` = 0 AND `ItemDropQuantity1` = 0 AND `ItemDrop2` = 79027;
