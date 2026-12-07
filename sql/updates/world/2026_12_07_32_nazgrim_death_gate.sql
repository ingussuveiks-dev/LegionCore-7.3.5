-- Nazgrim (passenger 107602) casts the native four-second Death Gate as line 4890 begins.
START TRANSACTION;

UPDATE `creature_template` SET `AIName`='SmartAI'
WHERE `entry`=107602 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
     `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,
     `target_type`,`comment`)
VALUES
    (107602,0,0,0,1,0,100,257,28556,28556,0,0,11,220016,1,'Nazgrim - During the raised dialogue - Cast Death Gate');

COMMIT;
