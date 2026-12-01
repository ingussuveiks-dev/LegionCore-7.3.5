-- The two historical Blacksmithing Plans events were assigned to the opposite chests.
UPDATE `gameobject_template` SET `Data6`=5301 WHERE `entry`=176325 AND `type`=3 AND `Data6`=5300;
UPDATE `gameobject_template` SET `Data6`=5300,`Data8`=27230
WHERE `entry`=176327 AND `type`=3 AND `Data6` IN (5300,5301) AND `Data8` IN (0,27230);

-- Use the surviving swordsmith location behind the plans and remove the idle duplicate.
UPDATE `event_scripts` SET `x`=3820.83,`y`=-3703.89,`z`=143.514,`o`=1.61207
WHERE `id`=5300 AND `delay`=5 AND `command`=10 AND `datalong`=11121;
DELETE FROM `creature` WHERE `guid`=252916 AND `id`=11121 AND `map`=329;

-- Opening the original plans can yield the crafting recipe. The quest objective remains the actual swordsmith's death.
INSERT INTO `gameobject_loot_template` (`Entry`,`Item`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (13722,12830,0,100,0,1,0,1,1,'Plans: Corruption - Blacksmithing Plans near the ziggurat')
ON DUPLICATE KEY UPDATE `Comment`=VALUES(`Comment`);
