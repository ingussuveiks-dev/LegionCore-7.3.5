-- The original item spells place a personal carcass and call Lar'korwi to the flat rock.
DELETE FROM `event_scripts` WHERE `id` = 3981 AND `delay` = 0 AND `command` = 10
    AND `datalong` = 9684 AND `x` BETWEEN -7197 AND -7196 AND `y` BETWEEN -2406 AND -2405;

-- The two item spells require separate native spell focuses, 603 then 604.
UPDATE `gameobject` SET `id` = 172619, `position_x` = -6976.7, `position_y` = -2060.27, `position_z` = -274.898,
    `orientation` = 0.838654, `rotation0` = 0, `rotation1` = 0, `rotation2` = SIN(0.838654 / 2), `rotation3` = COS(0.838654 / 2)
WHERE `guid` = 55557 AND `id` = 169216 AND `map` = 1 AND `zoneId` = 490;
DELETE FROM `creature` WHERE `guid` = 178017 AND `id` = 9684 AND `map` = 1 AND `zoneId` = 490;

-- A genuine Torwa pouch supplies both required, reusable items.
UPDATE `item_loot_template` SET `Chance` = 100
WHERE `Entry` = 11568 AND `Item` IN (11569,11570) AND `QuestRequired` = 1 AND `Reference` = 0;

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(15118,'spell_ungoro_larkorwi_bait'),
(15119,'spell_ungoro_larkorwi_bait');
