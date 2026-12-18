-- The original Kota Kon at Kota Basecamp and the unrelated riding template.
UPDATE `creature_template` SET `npcflag`=`npcflag` | 1, `gossip_menu_id`=60587, `ScriptName`='npc_burlap_camp_kota' WHERE `entry`=60587;
UPDATE `creature_template` SET `ScriptName`='npc_burlap_kota_vehicle', `spell1`=117623, `spell2`=117677, `spell4`=117671 WHERE `entry`=60754;
UPDATE `creature_template` SET `ScriptName`='npc_burlap_hozen' WHERE `entry` IN (60742,60743,60744,60745,60746,60747,60749,60752,60753);

INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 379713,60587,870,5841,6157,1,1,2733.21,2171.56,590.687,2.32129,120
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=379713);

INSERT INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES (60587,1,60197)
ON DUPLICATE KEY UPDATE `Probability0`=1,`BroadcastTextID0`=60197;
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (60587,60587);

-- A Fair Trade precedes the first outing. The daily follows that outing without another flask.
UPDATE `quest_template_addon` SET `PrevQuestID`=30746 WHERE `ID`=30747;
UPDATE `quest_template_addon` SET `PrevQuestID`=30747, `ProvidedItemCount`=0 WHERE `ID`=30821;
UPDATE `quest_template` SET `StartItem`=0 WHERE `ID`=30821 AND `StartItem`=81183;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN
('spell_burlap_begin_ride','spell_burlap_leap_impact','spell_burlap_headbutt','spell_burlap_heavy_handed','spell_burlap_snack','spell_burlap_snack_finish');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(117621,'spell_burlap_begin_ride'),(117632,'spell_burlap_leap_impact'),(117677,'spell_burlap_headbutt'),
(117676,'spell_burlap_heavy_handed'),(117671,'spell_burlap_snack'),(117673,'spell_burlap_snack_finish');

-- Hozen Snack and Leap Smash's landing damage select the native Hozen entries.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (117632,117671) AND `SourceGroup`=1 AND `ConditionTypeOrReference`=31 AND `ConditionValue2` IN (60742,60743,60744,60745,60746,60747,60749,60752,60753);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`Comment`)
SELECT 13,1,spells.spell,hozen.group_id,31,0,3,hozen.entry,'Burlap Grind - trail Hozen target'
FROM (SELECT 117632 AS spell UNION ALL SELECT 117671) spells
CROSS JOIN (SELECT 0 AS group_id,60742 AS entry UNION ALL SELECT 1,60743 UNION ALL SELECT 2,60744
    UNION ALL SELECT 3,60745 UNION ALL SELECT 4,60746 UNION ALL SELECT 5,60747
    UNION ALL SELECT 6,60749 UNION ALL SELECT 7,60752 UNION ALL SELECT 8,60753) hozen;
