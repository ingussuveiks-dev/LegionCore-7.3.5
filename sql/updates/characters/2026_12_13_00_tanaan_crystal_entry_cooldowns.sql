-- Remove the old entry-wide outdoor cooldown. Per-spawn cooldowns remain valid.
DELETE FROM `character_loot_cooldown`
WHERE `entry`=243794 AND `type`=0 AND `difficultyID`=0 AND `respawnTime`=0;
