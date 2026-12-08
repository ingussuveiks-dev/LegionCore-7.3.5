-- Restore Syndrelle's story Wisp at the native 22908 bond objective marker.
START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='vehicle_valsharah_bonded_wisp', `spell1`=222728
WHERE `entry`=110572 AND `VehicleId`=4886 AND `AIName`='' AND `ScriptName`='' AND `spell1`=0;

INSERT IGNORE INTO `phase_definitions`
    (`zoneId`,`entry`,`phasemask`,`PhaseId`,`PreloadMapID`,`VisibleMapID`,`UiWorldMapAreaID`,`flags`,`comment`)
VALUES (7558,1747,0,'6406',0,0,0,0,'Wisp in the Willows - bonded Wisp source');

INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`PhaseId`,`phaseMask`,
     `position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`curhealth`,`curmana`,`MovementType`)
VALUES (25310572,110572,1220,7558,7558,1,'6406',1,2459,6614,136.467,3.8,300,1,0,0);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (23,7558,1747,0,0,9,0,39354,0,0,0,0,'','Wisp in the Willows - active story'),
    (23,7558,1747,0,1,9,0,44825,0,0,0,0,'','Wisp in the Willows - resume retained version'),
    (18,110572,219856,0,0,9,0,39354,0,0,0,0,'','Wisp Bond - active story'),
    (18,110572,219856,0,1,9,0,44825,0,0,0,0,'','Wisp Bond - resume retained version'),
    (13,1,222728,0,0,31,0,3,111876,0,0,0,'','Grow Tree - Budding Tree');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (219856,'spell_valsharah_wisp_bond'),(222728,'spell_valsharah_wisp_grow_tree');

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
SELECT -CAST(`guid` AS SIGNED),0,0,63,100,11,222684,2,1,'Hidden Pools - publish Grouper Trigger after the bunny enters the world'
FROM `creature` WHERE `id`=55370 AND `map`=1220 AND `areaId`=8387 AND
    `guid` IN (287128,287131,287132,287151,287152,287155,287157,287158,287159,287161,287164);

INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`)
VALUES (12452,'at_valsharah_wisp_grouper');

INSERT IGNORE INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (8262,12452,0,1,15,4194304,222682,'Grouper Trigger - accept only the nearby story Wisp');

COMMIT;
