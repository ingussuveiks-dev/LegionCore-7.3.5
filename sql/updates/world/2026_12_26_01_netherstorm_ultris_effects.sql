-- Restore the native tremors and storm collapse after the Void Conduit dies.
START TRANSACTION;
SET @ultris_effects := (
    (SELECT COUNT(*)=2 AND SUM(map=530 AND zoneId=3523 AND ((guid=27266 AND id=20899 AND spawntimesecs=30)
        OR (guid=23640 AND id=19565 AND spawntimesecs=300)))=2 FROM `creature` WHERE id IN (20899,19565))
    AND (SELECT COUNT(*)=3 AND SUM((entry IN(19565,20933) AND AIName='' AND ScriptName='') OR
        (entry=19554 AND ScriptName='npc_netherstorm_dimensius'))=3 FROM `creature_template` WHERE entry IN(19554,19565,20933))
    AND (SELECT COUNT(*)=3 AND SUM(entryorguid=20899 AND source_type=0 AND id IN(0,1,2))=3 FROM `smart_scripts`
        WHERE (entryorguid IN(19565,20899,20933,-23640,-27266) AND source_type=0) OR (entryorguid=2093300 AND source_type=9))
    AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE CreatureID=19554 AND GroupID=1)
);

UPDATE `creature_template` SET AIName='SmartAI' WHERE @ultris_effects=1 AND entry IN(19565,20933);
UPDATE `creature` SET spawntimesecs=60 WHERE @ultris_effects=1 AND guid IN(23640,27266);

INSERT INTO `creature_text` (CreatureID,GroupID,ID,`Text`,`Type`,Language,Probability,BroadcastTextID,`comment`)
SELECT 19554,1,0,'You only hasten the inevitable!',14,0,100,18602,'Dimensius - Void Conduit destroyed' WHERE @ultris_effects=1;

INSERT INTO `smart_scripts` (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,action_type,
    action_param1,action_param2,target_type,target_param1,target_param2,target_param3,`comment`)
SELECT 20899,0,3,4,6,100,0,0,45,1,1,19,19554,120,0,'Void Conduit - On Death - Notify dormant Dimensius' WHERE @ultris_effects=1
UNION ALL SELECT 20899,0,4,5,61,100,0,0,45,1,1,9,20933,0,100,'Void Conduit - On Death - Start nearby tremors' WHERE @ultris_effects=1
UNION ALL SELECT 20899,0,5,0,61,100,0,0,45,1,1,10,23640,19565,0,'Void Conduit - On Death - Close the original storm' WHERE @ultris_effects=1
UNION ALL SELECT 19565,0,0,0,38,100,1,1,41,0,0,1,0,0,0,'Enormous Void Storm - On Data Set - Despawn self' WHERE @ultris_effects=1
UNION ALL SELECT 20933,0,0,1,38,100,1,1,11,35761,2,1,0,0,0,'Ultris Camera Shaker - On Data Set - Start Ultris Explosion' WHERE @ultris_effects=1
UNION ALL SELECT 20933,0,1,0,61,100,0,0,80,2093300,2,1,0,0,0,'Ultris Camera Shaker - On Data Set - Start five pulses' WHERE @ultris_effects=1;

INSERT INTO `smart_scripts` (entryorguid,source_type,id,event_type,event_chance,event_param1,event_param2,action_type,
    action_param1,action_param2,target_type,`comment`)
SELECT 2093300,9,pulse.id,0,100,1000,1000,11,35763,2,1,'Ultris Camera Shaker - Delayed explosion pulse'
    FROM (SELECT 0 AS id UNION ALL SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3 UNION ALL SELECT 4) AS pulse
    WHERE @ultris_effects=1;

SET @ultris_effects := NULL;
COMMIT;
