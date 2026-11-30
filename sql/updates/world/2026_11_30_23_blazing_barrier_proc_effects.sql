-- Blazing Barrier's native effects are absorb (0), retaliation (1), and a
-- passive damage-taken modifier (2). Only the first two enter proc dispatch.
-- Leave the native hit masks, chance, absorb and retaliation spell unchanged.
INSERT INTO `spell_proc_event` (`entry`, `effectmask`)
SELECT 235313, 3
WHERE NOT EXISTS (SELECT 1 FROM `spell_proc_event` WHERE `entry` = 235313);
