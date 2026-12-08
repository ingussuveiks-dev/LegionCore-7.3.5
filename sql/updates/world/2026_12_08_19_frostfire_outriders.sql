-- Restore the two parallel Grimfrost Hill offers and the existing Frostwolf corpse interaction.
START TRANSACTION;

UPDATE `quest_template_addon` SET `PrevQuestID`=0
WHERE (`ID`=33125 AND `PrevQuestID`=33943) OR (`ID`=33132 AND `PrevQuestID`=33125);

UPDATE `quest_template_addon` SET `NextQuestID`=0
WHERE (`ID` IN(33125,33264) AND `NextQuestID`=33132) OR (`ID`=33943 AND `NextQuestID`=33125);

UPDATE `quest_template` SET `RewardNextQuest`=0 WHERE `ID`=33125 AND `RewardNextQuest`=33132;

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`phaseMask`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`curmana`,`MovementType`)
VALUES
    (25310573,72976,1116,6720,6817,1,'',1,6273,3469,134.95,5.3,300,1,0,0),
    (25310574,73571,1116,6720,6817,1,'',1,6274.3,3468.5,134.9,5.3,300,1,0,0);

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry` IN(72976,72959,73467,73466) AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `creature_addon` (`guid`,`bytes1`,`bytes2`,`auras`)
VALUES (25310573,1,1,''),(334427,7,1,''),(334409,7,1,''),(334434,7,1,'');

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`action_type`,`action_param1`,`target_type`,`comment`)
VALUES
    (-334427,0,0,8,100,145949,33,72959,7,'Outrider Vorg - credit the burning interaction'),
    (-334409,0,0,8,100,145949,33,73467,7,'Outrider Lukar - credit the burning interaction'),
    (-334434,0,0,8,100,145949,33,73466,7,'Outrider Balul - credit the burning interaction'),
    (-25310573,0,0,20,100,33125,1,0,7,'Outrider Urukag - farewell when Gut Guttra was already rewarded'),
    (-25310573,0,1,20,100,33132,1,0,7,'Outrider Urukag - farewell when A Proper Parting was already rewarded');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 18,`npc_entry`,145949,0,0,9,0,33125,0,0,0,0,'','Burn Frostwolf Bodies - active A Proper Parting'
FROM `npc_spellclick_spells` WHERE `npc_entry` IN(72959,73467,73466) AND `spell_id`=145949
UNION ALL
SELECT 18,`npc_entry`,145949,0,0,41,0,33125,`npc_entry`,1,1,0,'','Burn Frostwolf Bodies - objective still needed'
FROM `npc_spellclick_spells` WHERE `npc_entry` IN(72959,73467,73466) AND `spell_id`=145949
UNION ALL
SELECT 18,`npc_entry`,145949,0,0,35,0,1,5,4,0,0,'','Burn Frostwolf Bodies - nearby player'
FROM `npc_spellclick_spells` WHERE `npc_entry` IN(72959,73467,73466) AND `spell_id`=145949
UNION ALL
SELECT 18,`npc_entry`,145949,0,0,36,0,0,0,0,0,0,'','Burn Frostwolf Bodies - living player'
FROM `npc_spellclick_spells` WHERE `npc_entry` IN(72959,73467,73466) AND `spell_id`=145949;

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (22,1,-334427,0,0,9,0,33125,0,0,0,0,'','Outrider Vorg - accepted quest'),
    (22,1,-334409,0,0,9,0,33125,0,0,0,0,'','Outrider Lukar - accepted quest'),
    (22,1,-334434,0,0,9,0,33125,0,0,0,0,'','Outrider Balul - accepted quest'),
    (22,1,-25310573,0,0,8,0,33132,0,0,0,0,'','Outrider Urukag - Gut Guttra already rewarded'),
    (22,2,-25310573,0,0,8,0,33125,0,0,0,0,'','Outrider Urukag - A Proper Parting already rewarded');

INSERT IGNORE INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
VALUES (72976,0,0,'You have *cough* restored this dying orc''s honor, champion. Farewell. And farewell, Snowpaw, my old friend...',12,0,100,81293,'Outrider Urukag farewell');

COMMIT;
