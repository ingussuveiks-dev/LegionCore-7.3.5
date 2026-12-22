-- Keep Ameer and his native 35679 summon. Only the Demolitionist uses the escort controller.
START TRANSACTION;

SET @demolitionist_original = EXISTS (
    SELECT 1 FROM `creature_template` WHERE `entry`=20802 AND `AIName`='SmartAI' AND `ScriptName`=''
) AND (
    SELECT COUNT(*)=8 AND SUM(
        (`entryorguid`,`source_type`,`id`,`event_type`,`action_type`,`action_param1`) IN (
            (20802,0,0,54,53,0),(20802,0,1,61,1,0),(20802,0,2,34,80,2080200),
            (2080200,9,0,0,1,1),(2080200,9,1,0,5,173),(2080200,9,2,0,1,2),
            (2080200,9,3,0,15,10406),(2080200,9,4,0,41,0)
        )
    )=8
    FROM `smart_scripts` WHERE (`entryorguid`=20802 AND `source_type`=0) OR (`entryorguid`=2080200 AND `source_type`=9)
) AND (
    SELECT COUNT(*)=10 AND SUM(`pointid`=10 AND ABS(`position_x`-3872.7)<0.001 AND ABS(`position_y`-2322.47)<0.001)=1
    FROM `waypoints` WHERE `entry`=20802
) AND (
    SELECT COUNT(*)=3 AND SUM((`GroupID`,`ID`,`BroadcastTextID`) IN ((0,0,18432),(1,0,18436),(2,0,18442)))=3
    FROM `creature_text` WHERE `CreatureID`=20802
);

UPDATE `creature_template`
SET `ScriptName`='npc_protectorate_demolitionist'
WHERE @demolitionist_original AND `entry`=20802 AND `AIName`='SmartAI' AND `ScriptName`='';

DELETE FROM `smart_scripts`
WHERE @demolitionist_original AND ((`entryorguid`=20802 AND `source_type`=0) OR (`entryorguid`=2080200 AND `source_type`=9));

-- A genuine acceptance starts the scripted summon even when the player is on global cooldown.
UPDATE `smart_scripts`
SET `action_param2`=2
WHERE @demolitionist_original AND `entryorguid`=20482 AND `source_type`=0 AND `id`=0 AND `event_type`=19
    AND `event_param1`=10406 AND `action_type`=85 AND `action_param1`=35679 AND `action_param2`=0 AND `target_type`=7;

-- The original ten working points already reach the conduit. Continue back to the recorded retreat point.
INSERT INTO `waypoints` (`entry`,`pointid`,`position_x`,`position_y`,`position_z`,`point_comment`)
SELECT 20802,11,3863.74,2349.79,115.382,'Protectorate Demolitionist retreat'
WHERE @demolitionist_original;

UPDATE `creature_text`
SET `GroupID`=CASE `GroupID` WHEN 1 THEN 4 WHEN 2 THEN 7 END
WHERE @demolitionist_original AND `CreatureID`=20802 AND (`GroupID`,`ID`,`BroadcastTextID`) IN ((1,0,18436),(2,0,18442));

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`)
SELECT textrow.`CreatureID`,textrow.`GroupID`,textrow.`ID`,textrow.`Text`,12,0,100,textrow.`BroadcastTextID`,textrow.`comment`
FROM (
    SELECT 20802 AS `CreatureID`,1 AS `GroupID`,0 AS `ID`,'By the second sun of K''aresh, look at this place! I can only imagine what Salhadaar is planning. Come on, let''s keep going.' AS `Text`,18433 AS `BroadcastTextID`,'Demolitionist - approach' AS `comment`
    UNION ALL SELECT 20802,2,0,'With this much void waste and run-off, a toxic void horror can''t be too far behind.',18434,'Demolitionist - ravine'
    UNION ALL SELECT 20802,3,0,'Look there, fleshling! Salhadaar''s conduits! He''s keeping well fed...',18435,'Demolitionist - conduits'
    UNION ALL SELECT 20802,5,0,'Done! Back up! Back up!',18437,'Demolitionist - planting finished'
    UNION ALL SELECT 20802,6,0,'Keep these things off me!',18438,'Demolitionist - under attack'
    UNION ALL SELECT 20802,6,1,'I''m under attack! I repeat, I am under attack!',18439,'Demolitionist - under attack'
    UNION ALL SELECT 20802,6,2,'I need to find a new line of work.',18440,'Demolitionist - under attack'
    UNION ALL SELECT 20474,0,0,'Protect the conduit! Stop the intruders!',18441,'Nexus-Stalker - conduit ambush'
) textrow
WHERE @demolitionist_original
ON DUPLICATE KEY UPDATE `Text`=`creature_text`.`Text`;

COMMIT;
