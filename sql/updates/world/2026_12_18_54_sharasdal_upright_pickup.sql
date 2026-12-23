-- Position the Sharas'dal model above the floor with its head pointing up.
-- Spell 209683 retains its original landing coordinates beneath the model.
UPDATE gameobject AS spawn
JOIN gameobject_template AS weapon ON weapon.entry = spawn.id
SET spawn.position_z = 806.63,
    spawn.rotation0 = 0, spawn.rotation1 = -0.70710678,
    spawn.rotation2 = 0, spawn.rotation3 = 0.70710678
WHERE spawn.guid = 134299 AND spawn.id = 249342 AND spawn.map = 1600 AND spawn.PhaseId = '7002'
    AND ABS(spawn.position_z - 805.731) < 0.001
    AND spawn.rotation0 = 0 AND spawn.rotation1 = 0 AND spawn.rotation2 = 0 AND spawn.rotation3 = 1
    AND weapon.displayId = 37929 AND weapon.ScriptName = 'go_art_sharasdal';
