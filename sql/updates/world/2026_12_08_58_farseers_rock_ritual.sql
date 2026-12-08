-- The original Goren are summoned by the placed Farseer for eligible defenders.
UPDATE `creature_template` SET `ScriptName`='npc_frostfire_ritual_goren'
WHERE `entry` IN (74352,74689) AND `ScriptName`='' AND `AIName`='';

-- Spell 145586 opens the original Draka wave-end package (scripts 10620 and 10630).
INSERT IGNORE INTO `spell_scene` (`SceneScriptPackageID`, `MiscValue`, `PlaybackFlags`, `CustomDuration`, `ScriptName`, `comment`)
VALUES (513, 230, 16, 0, NULL, 'Flaming Goren - wave-end scene');
