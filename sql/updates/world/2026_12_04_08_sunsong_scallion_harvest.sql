-- Bind the original commercial seeds, their bulk version, the farming plot and the ordinary harvest.
INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
 (111003, 'spell_sunsong_scallion_bed'), (123388, 'spell_sunsong_scallion_bed'),
 (123389, 'spell_sunsong_scallion_bed'), (123375, 'spell_sunsong_harvest_scallions');

INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`, `add_npc_flag`)
 VALUES (63165, 123375, 1, 0, 1);

-- The native harvest opens its own spell loot. Keep the yield available even if the player already has market Scallions.
INSERT IGNORE INTO `spell_loot_template` (`Entry`, `Item`, `Currency`, `Reference`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`)
 VALUES (123375, 74843, 0, 0, 100, 0, 1, 0, 5, 5, 'Ordinary Scallion harvest - Gina Mudclaw vote');
