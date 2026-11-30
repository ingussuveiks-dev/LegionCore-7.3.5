START TRANSACTION;

-- The original trigger begins the rescue. Only the completed rescue can credit 45940.
UPDATE `areatrigger_scripts`
SET `ScriptName`='at_plaguewood_rescue'
WHERE `entry`=6300 AND `ScriptName`='SmartTrigger';

DELETE FROM `smart_scripts`
WHERE `entryorguid`=6300 AND `source_type`=2 AND `id`=0 AND `link`=0
  AND `event_type`=46 AND `event_param1`=6300 AND `action_type`=33 AND `action_param1`=45940
  AND `target_type`=7
  AND EXISTS (SELECT 1 FROM `areatrigger_scripts` WHERE `entry`=6300 AND `ScriptName`='at_plaguewood_rescue');

-- Captured destination anchors for the summon spells still present in 7.3.5.
INSERT INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`)
SELECT source.id,0,source.x,source.y,source.z,source.o FROM (
    SELECT 85649 AS id,3008.63 AS x,-3434.42 AS y,151.157 AS z,2.85679 AS o
    UNION ALL SELECT 85650,3006.69,-3429.41,149.709,5.01269
    UNION ALL SELECT 85651,3009.84,-3457.00,152.238,2.01640
    UNION ALL SELECT 85652,3009.84,-3457.00,152.238,2.01640
    UNION ALL SELECT 85653,3009.84,-3457.00,152.238,2.01640
    UNION ALL SELECT 85655,2993.03,-3453.21,152.206,0.692997
    UNION ALL SELECT 85663,3003.78,-3443.88,152.644,1.38180
    UNION ALL SELECT 85680,2993.03,-3453.21,152.206,0.692997
) source
WHERE NOT EXISTS (SELECT 1 FROM `spell_target_position` existing WHERE existing.id=source.id);

-- 916 is the single-seat viewpoint already used for the Westfall vision camera.
UPDATE `creature_template` SET `VehicleId`=916,`ScriptName`='npc_plaguewood_rescue_camera'
WHERE `entry`=45965 AND `VehicleId`=0 AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_plaguewood_rescue_combat'
WHERE `entry` IN (45956,45957,45958,45959,45960,45978) AND `AIName`='' AND `ScriptName`='';

UPDATE `creature_template` SET `ScriptName`='npc_plaguewood_rescued_gidwin'
WHERE `entry`=45730 AND `AIName`='' AND `ScriptName`='';

-- Short reconstructed dialogue. The original broadcast entries were not recovered.
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`comment`)
SELECT source.actor,0,0,source.line,12,0,100,'Plaguewood rescue'
FROM (
    SELECT 45956 AS actor, 'The ritual will begin soon.' AS line
    UNION ALL SELECT 45957,'Gidwin! We are getting you out of here.'
    UNION ALL SELECT 45955,'Tarenar! I knew you would find me.'
) source
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` existing WHERE existing.CreatureID=source.actor AND existing.GroupID=0);

COMMIT;
