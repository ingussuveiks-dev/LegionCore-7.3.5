-- Run against the world schema after applying the Shattrath scenario migration.
-- Every row must return 1 in the Passed column.
SELECT 'Instance 1207 registration' AS CheckName, COUNT(*) = 1 AS Passed
FROM instance_template
WHERE map = 1207 AND parent = 1116 AND script = 'instance_battle_for_shattrath'
UNION ALL
SELECT 'Scenario 331 normal admission', COUNT(*) = 1
FROM scenario_data
WHERE ScenarioID = 331 AND MapID = 1207 AND DifficultyID = 12 AND LfgDungeonID = 778
UNION ALL
SELECT 'Native guide callbacks', COUNT(*) = 2
FROM creature_template
WHERE entry IN (77192,77195) AND ScriptName = 'npc_shattrath_scenario_guide'
UNION ALL
SELECT 'Talador portal callback', COUNT(*) = 1
FROM gameobject_template
WHERE entry = 231620 AND ScriptName = 'go_shattrath_talador_portal'
UNION ALL
SELECT 'Flagship spell bindings', COUNT(*) = 2
FROM spell_script_names
WHERE (spell_id,ScriptName) IN ((168261,'spell_shattrath_marked_for_death'),(177698,'spell_shattrath_killing_blow'))
UNION ALL
SELECT 'Killing Blow targets only living Orgrim',
       COUNT(*) = 2 AND SUM(ConditionTypeOrReference = 31 AND ConditionValue1 = 3 AND ConditionValue2 = 77257) = 1
       AND SUM(ConditionTypeOrReference = 36) = 1 AND SUM(ElseGroup OR ConditionTarget OR NegativeCondition) = 0
FROM conditions
WHERE SourceTypeOrReferenceId = 13 AND SourceGroup = 1 AND SourceEntry = 177698 AND SourceId = 0
UNION ALL
SELECT 'Prepared and retry Iron Star conditions for both factions',
       COUNT(*) = 34 AND COUNT(DISTINCT ElseGroup) = 4
FROM conditions
WHERE SourceTypeOrReferenceId = 18 AND SourceGroup = 86671 AND SourceEntry = 173525 AND SourceId = 0
UNION ALL
SELECT 'Flagship story dialogue',
       COUNT(*) = 3 AND SUM((CreatureID,GroupID,ID,BroadcastTextID) IN
           ((77256,12,0,85883),(77256,13,0,85879),(77193,12,0,80392))) = 3
FROM creature_text
WHERE (CreatureID,GroupID,ID) IN ((77256,12,0),(77256,13,0),(77193,12,0))
UNION ALL
SELECT 'Original deck bomb and click', COUNT(*) = 1
FROM creature_template AS bomb
JOIN npc_spellclick_spells AS click ON click.npc_entry = bomb.entry
WHERE bomb.entry = 79443 AND bomb.ScriptName = 'npc_shattrath_deck_bomb'
    AND click.spell_id = 169014 AND click.cast_flags = 0
UNION ALL
SELECT 'Deck bomb pickup and throw guards', COUNT(*) = 2
FROM spell_script_names
WHERE (spell_id,ScriptName) IN ((169014,'spell_shattrath_pick_up_bomb'),(169016,'spell_shattrath_throw_bomb'))
UNION ALL
SELECT 'Machinist bomb and napalm bindings', COUNT(*) = 5
FROM spell_script_names
WHERE (spell_id,ScriptName) IN ((168386,'spell_shattrath_lob_bomb'),(168367,'spell_shattrath_bomb_frenzy'),
    (168373,'spell_shattrath_bomb_fuse'),(168118,'spell_shattrath_machinist_bomb_damage'),
    (168126,'spell_shattrath_machinist_napalm'));
