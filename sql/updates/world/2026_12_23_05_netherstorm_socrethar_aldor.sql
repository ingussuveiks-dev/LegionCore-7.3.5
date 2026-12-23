-- Reconnect the original Socrethar Event Trigger to the Aldor escort at the portal landing.
START TRANSACTION;
SET @socrethar_aldor := (
    (SELECT COUNT(*)=3 AND SUM(
        (`entry`=23491 AND `AIName`='' AND `ScriptName`='') OR
        (`entry`=18537 AND `AIName`='' AND `ScriptName`='' AND `gossip_menu_id`=8117) OR
        (`entry`=20132 AND `AIName`='SmartAI' AND `ScriptName`=''))=3
        FROM `creature_template` WHERE `entry` IN (23491,18537,20132))
    AND (SELECT COUNT(*)=2 AND SUM(`map`=530 AND ((`guid`=25273 AND `id`=20132) OR (`guid`=27049 AND `id`=20794)))=2
        FROM `creature` WHERE `guid` IN (25273,27049,410409) OR `id`=23491)
    AND EXISTS (SELECT 1 FROM `quest_template` WHERE `ID`=10409 AND `StartItem`=29796)
    AND EXISTS (SELECT 1 FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=20132 AND `id`=0
        AND `event_type`=11 AND `action_type`=11 AND `action_param1`=37539 AND `target_type`=1)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` IN (35596,35598,35599,35600))
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (35598,35599,35600))
);

UPDATE `creature_template` SET `ScriptName`=CASE `entry`
    WHEN 23491 THEN 'npc_aldor_socrethar_trigger'
    WHEN 18537 THEN 'npc_aldor_socrethar_adyen'
    WHEN 20132 THEN 'npc_aldor_socrethar_boss' END
WHERE @socrethar_aldor=1 AND `entry` IN (23491,18537,20132);

INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,
    `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 410409,23491,530,3523,3742,1,1,'',4819.2363,3775.88,210.25194,5.51524,120
WHERE @socrethar_aldor=1;

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 35596,'spell_aldor_socrethar_scene' WHERE @socrethar_aldor=1
UNION ALL SELECT 35598,'spell_aldor_socrethar_scene' WHERE @socrethar_aldor=1
UNION ALL SELECT 35599,'spell_aldor_socrethar_scene' WHERE @socrethar_aldor=1
UNION ALL SELECT 35600,'spell_aldor_socrethar_scene' WHERE @socrethar_aldor=1;

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
    `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 13,1,35598,0,0,31,0,3,18538,0,0,0,'','Wrath of Socrethar: Ishanah' WHERE @socrethar_aldor=1
UNION ALL SELECT 13,3,35599,0,0,31,0,3,18538,0,0,0,'','Resurrection: Ishanah' WHERE @socrethar_aldor=1
UNION ALL SELECT 13,1,35600,0,0,31,0,3,20794,0,0,0,'','Wrath of Socrethar: Kaylaan' WHERE @socrethar_aldor=1;

SET @socrethar_aldor := NULL;
COMMIT;
