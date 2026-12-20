-- Credit High Council only when all three of the original councilors are dead.
UPDATE `instance_encounters` SET `creditType`=2,`comment`='Hellfire High Council'
WHERE `entry`=1798 AND `creditEntry`=92146 AND `creditType`=0;

-- Instance progression replaces the former single-creature SmartAI boss state and its door toggles.
DELETE FROM `creature_ai_instance` WHERE `entry`=92146 AND `bossid`=4 AND `instanceId`=1448;
DELETE FROM `smart_scripts` WHERE `entryorguid`=92146 AND `source_type`=0
    AND ((`id` IN (5,6,7) AND `action_type`=9 AND `target_param1`=242457)
      OR (`id` IN (8,10) AND `event_type`=21 AND `action_type`=45)
      OR (`id` IN (17,18) AND `action_type`=107));

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,
 `action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,
 `target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(92142,0,10,0,7,0,100,0,0,0,0,0,35,1000001,0,0,0,0,0,1,0,0,0,0,0,0,0,'Jubei’thos - On Evade - Notify own Council instance'),
(92144,0,15,0,7,0,100,0,0,0,0,0,35,1000001,0,0,0,0,0,1,0,0,0,0,0,0,0,'Dia Darkwhisper - On Evade - Notify own Council instance'),
(92146,0,30,0,7,0,100,0,0,0,0,0,35,1000001,0,0,0,0,0,1,0,0,0,0,0,0,0,'Gurtogg Bloodboil - On Evade - Notify own Council instance');

-- Keep both summoned councilors' unused gear templates inactive. Their only active loot slot is the shared quest item.
UPDATE `creature_template` SET `lootid`=921420 WHERE `entry`=92142 AND `lootid`=0;
UPDATE `creature_template` SET `lootid`=921440 WHERE `entry`=92144 AND `lootid`=0;
INSERT IGNORE INTO `creature_loot_template`
(`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(921420,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: final High Council corpse, Jubei''thos'),
(921440,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: final High Council corpse, Dia Darkwhisper'),
(92146,127115,0,0,100,1,23,0,1,1,'Tome of Chaos: final High Council corpse, Gurtogg Bloodboil');
