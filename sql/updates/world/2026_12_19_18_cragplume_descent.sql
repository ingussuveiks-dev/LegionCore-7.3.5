-- The Descent uses the original creature and click at their two lower-floor quest POIs.
UPDATE `creature_template` SET `ScriptName`='npc_cragplume_earthwarden' WHERE `entry`=78257 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_cragplume_descent_guide' WHERE `entry`=78335 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_cragplume_escape_crow' WHERE `entry`=78338 AND `ScriptName`='';

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 19616950,78257,1116,6721,6885,6647,815,160.90,4.90,90
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=19616950 OR (`id`=78257 AND `map`=1116));
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 19616951,78296,1116,6721,6885,6643,858,161.65,4.80,180
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=19616951 OR (`id`=78296 AND `map`=1116));

INSERT INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES
(9928,'at_cragplume_descent'),(9936,'at_cragplume_descent'),(9937,'at_cragplume_descent'),
(9938,'at_cragplume_descent'),(9939,'at_cragplume_descent')
ON DUPLICATE KEY UPDATE `entry`=`areatrigger_scripts`.`entry`;

-- Cast the original self-effect from the clicker while retaining the clicked Heart GUID.
UPDATE `npc_spellclick_spells` SET `cast_flags`=1 WHERE `npc_entry`=78296 AND `spell_id`=158042 AND `cast_flags`=0;
DELETE FROM `spell_script_names` WHERE (`spell_id`,`ScriptName`) IN ((158042,'spell_cragplume_collect_heart'),(160414,'spell_cragplume_seismic_shockwave'));
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (158042,'spell_cragplume_collect_heart'),(160414,'spell_cragplume_seismic_shockwave');
DELETE FROM `spell_loot_template` WHERE `Entry`=158042 AND `Item`=110295 AND `Currency`=0 AND `Reference`=0;
INSERT INTO `spell_loot_template` (`Entry`,`Item`,`Currency`,`Reference`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`)
VALUES (158042,110295,0,0,100,1,1,0,1,1,'Collect Colossal Heart - The Descent');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=78296 AND `SourceEntry`=158042
  AND `ConditionTarget`=0 AND (`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`) IN
  ((9,34338,0),(41,34338,78294),(41,34338,78257),(2,110295,1));
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,78296,158042,0,0,9,0,34338,0,0,0,0,'','The Descent is active'),
(18,78296,158042,0,0,41,0,34338,78294,1,0,0,'','Cragplume Cauldron was investigated'),
(18,78296,158042,0,0,41,0,34338,78257,1,0,0,'','Abyssal Earthwarden was defeated'),
(18,78296,158042,0,0,2,0,110295,1,1,1,0,'','No Heart of Gorgorek already owned');

-- Let the native abandon path clear a Heart taken during the discarded attempt.
UPDATE `quest_template` SET `ItemDrop1`=110295, `ItemDropQuantity1`=1
WHERE `ID`=34338 AND `ItemDrop1`=0 AND `ItemDropQuantity1`=0;
