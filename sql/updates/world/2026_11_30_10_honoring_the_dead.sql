-- Connect the four original Taurajo corpses to the native spirit summons.
START TRANSACTION;

SET @funeral_original := (
    (SELECT COUNT(*) FROM `creature_template` WHERE `entry` IN (37747, 37756, 37758, 37759) AND `AIName`='' AND `ScriptName`='')=4
    AND (SELECT COUNT(*) FROM `creature` WHERE `map`=1 AND `zoneId`=4709 AND `areaId`=4851
        AND ((`guid`=90499 AND `id`=3703) OR (`guid`=90454 AND `id`=6387) OR (`guid`=90502 AND `id`=5944) OR (`guid`=90484 AND `id`=10378)))=4
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE `spell_id` IN (-70476, 70476))
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=70476)
    AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID` IN (37747, 37756, 37758, 37759) AND `GroupID` IN (0, 1))
);

UPDATE `creature_template` SET `ScriptName`='npc_barrens_funeral_spirit'
WHERE @funeral_original AND `entry` IN (37747, 37756, 37758, 37759);

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 70476, 'spell_barrens_funeral_rites' WHERE @funeral_original;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
SELECT 13, 1, 70476, 0, 0, 31, 0, 3, 3703, 0, 0, 'Funeral Rites can target Krulmoo' WHERE @funeral_original
UNION ALL
SELECT 13, 1, 70476, 0, 1, 31, 0, 3, 6387, 0, 0, 'Funeral Rites can target Dranh' WHERE @funeral_original
UNION ALL
SELECT 13, 1, 70476, 0, 2, 31, 0, 3, 5944, 0, 0, 'Funeral Rites can target Yonada' WHERE @funeral_original
UNION ALL
SELECT 13, 1, 70476, 0, 3, 31, 0, 3, 10378, 0, 0, 'Funeral Rites can target Omusa' WHERE @funeral_original;

INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`comment`)
SELECT 37747,0,0,'',12,0,100,0,0,0,37319,'Krulmoo - Funeral Rites' WHERE @funeral_original
UNION ALL
SELECT 37756,0,0,'',12,0,100,0,0,0,37322,'Dranh - Funeral Rites' WHERE @funeral_original
UNION ALL
SELECT 37758,0,0,'',12,0,100,0,0,0,37323,'Yonada - Funeral Rites' WHERE @funeral_original
UNION ALL
SELECT 37759,0,0,'',12,0,100,0,0,0,37324,'Omusa - Funeral Rites' WHERE @funeral_original
UNION ALL
SELECT 37759,1,0,'',12,0,100,0,0,0,37325,'Omusa - Funeral Rites farewell' WHERE @funeral_original;

COMMIT;
