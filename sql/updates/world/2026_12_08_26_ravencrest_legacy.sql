-- Restore the matching 26972 entrance, actors and stage bindings for Ravencrest's Legacy.
START TRANSACTION;

INSERT IGNORE INTO `lfg_entrances` (`dungeonId`,`position_x`,`position_y`,`position_z`,`orientation`)
VALUES (1354,3264.82,7287.42,90.77,4.13154);

INSERT IGNORE INTO `scenario_data` (`ScenarioID`,`MapID`,`DifficultyID`,`Team`,`Class`,`LfgDungeonID`)
VALUES (1179,1646,12,0,0,1354);

INSERT IGNORE INTO `instance_template` (`map`,`parent`,`script`,`allowMount`,`bonusChance`)
VALUES (1646,1220,'instance_ravencrest_legacy',0,0);

INSERT IGNORE INTO `creature_template` (`entry`,`faction`,`AIName`)
VALUES (113825,2856,'CombatAI');

UPDATE `creature_template` SET `npcflag`=`npcflag` | 1,`ScriptName`='npc_ravencrest_legacy_interaction'
WHERE `entry` IN(113160,114214) AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `npcflag`=`npcflag` | 16777216
WHERE `entry`=113824 AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `AIName`='CombatAI'
WHERE `entry` IN(113555,113786,114137,113436) AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `spell1`=202277,`spell2`=202290,`spell3`=202420,`spell4`=202861,`spell5`=219336
WHERE `entry`=113555 AND `AIName`='CombatAI' AND `spell1`=0;
UPDATE `creature_template` SET `spell1`=183224 WHERE `entry`=113786 AND `AIName`='CombatAI' AND `spell1`=0;
UPDATE `creature_template` SET `spell1`=223204,`spell2`=223206,`spell3`=226670
WHERE `entry`=113825 AND `AIName`='CombatAI' AND `spell1`=0;
UPDATE `creature_template` SET `spell1`=218637,`spell2`=218659,`spell3`=219110,`spell4`=219112
WHERE `entry`=114137 AND `AIName`='CombatAI' AND `spell1`=0;
UPDATE `creature_template` SET `spell1`=215377,`spell2`=218885
WHERE `entry`=113436 AND `AIName`='CombatAI' AND `spell1`=0;

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
VALUES (113361,44414),(113361,44415),(113355,44416);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (13,3,224934,0,0,31,0,3,113988,0,0,0,'','Arcane Siphon targets Moon Guard Acolytes'),
    (13,11,227072,0,0,31,0,3,113042,0,0,0,'','Fel Domination targets the controlled Illidan'),
    (13,3,227161,0,0,31,0,3,113436,0,0,0,'','Collapsing Star binds the Colossal Siegebreaker'),
    (13,3,227236,0,0,31,0,3,113436,0,0,0,'','Collapsing Star resolves on the Colossal Siegebreaker'),
    (19,0,44414,0,0,22,0,1646,0,0,0,0,'','Felspawns of Lothros - the Ravencrest scenario'),
    (19,0,44415,0,0,22,0,1646,0,0,0,0,'','The Red Axe - the Ravencrest scenario'),
    (19,0,44416,0,0,22,0,1646,0,0,0,0,'','Hunter of Night - the Ravencrest scenario'),
    (19,0,44414,0,0,9,0,44479,0,0,0,0,'','Felspawns of Lothros - the active Ravencrest quest'),
    (19,0,44415,0,0,9,0,44479,0,0,0,0,'','The Red Axe - the active Ravencrest quest'),
    (19,0,44416,0,0,9,0,44479,0,0,0,0,'','Hunter of Night - the active Ravencrest quest');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (226790,'RavencrestLegacy::Closing'),(224934,'RavencrestLegacy::Siphon'),(224934,'RavencrestLegacy::SiphonLeech'),
       (227232,'RavencrestLegacy::FinaleSpell'),(227161,'RavencrestLegacy::FinaleSpell'),(227236,'RavencrestLegacy::FinaleSpell'),
       (224191,'RavencrestLegacy::Launch');

INSERT IGNORE INTO `spell_area` (`spell`,`area`,`quest_start`,`autocast`,`quest_start_status`)
VALUES (226965,7661,44479,1,8);

-- Remove the old local shortcut once the native scenario is available.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=113857 AND `source_type`=0 AND `id`=3 AND `event_type`=62
  AND `event_param1`=20524 AND `event_param2`=0 AND `action_type`=205 AND `action_param1`=152 AND `action_param2`=1179;
DELETE FROM `gossip_menu_option`
WHERE `MenuID`=20524 AND `OptionID`=0 AND `OptionText`='I want to skip quest [Ravencrests legacy]';

COMMIT;
