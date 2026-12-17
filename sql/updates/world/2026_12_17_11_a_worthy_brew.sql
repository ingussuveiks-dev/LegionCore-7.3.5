-- Halfhill inn version of Chen, beside the table near the 26972 objective pin.
INSERT INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`)
SELECT 14620015,64946,870,5805,6354,1,1,-233,510,190.897,4.7,120
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE (`map`=870 AND `id`=64946) OR `guid`=14620015);

UPDATE `creature_template` SET `ScriptName`='npc_halfhill_ella_chen'
WHERE `entry`=64946 AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (127141,'spell_halfhill_ella_brew');

INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
VALUES (64946,0,0,'',12,0,100,65916,'Chen Stormstout - Ella brew reaction');
