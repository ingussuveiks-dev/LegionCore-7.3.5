-- DungeonEncounter 26972 names bind the native bosses on map 1182.
-- Leave completion scoped to the dungeon assigned to each LFG party.
INSERT IGNORE INTO instance_encounters (entry, difficulty, creditType, creditEntry, lastEncounterDungeon, comment)
SELECT expected.encounter, -1, 0, expected.creature, 0, expected.description
FROM (
    SELECT 1678 AS encounter, 75927 AS creature, 'boss_azzakel' AS boss_script, 'Azzakel, Vanguard of the Legion' AS description
    UNION ALL SELECT 1685, 76177, 'boss_nyami', 'Soulbinder Nyami'
    UNION ALL SELECT 1686, 75839, 'boss_kaathar', 'Vigilant Kaathar'
    UNION ALL SELECT 1714, 77734, 'boss_teronogor', 'Teron''gor'
) AS expected
JOIN creature_template AS boss ON boss.entry=expected.creature AND boss.ScriptName=expected.boss_script
JOIN instance_template AS dungeon ON dungeon.map=1182 AND dungeon.script='instance_auchindoun'
WHERE NOT EXISTS (
    SELECT 1 FROM instance_encounters AS existing WHERE existing.entry=expected.encounter
);
