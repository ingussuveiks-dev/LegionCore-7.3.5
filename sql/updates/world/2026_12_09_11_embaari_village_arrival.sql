-- Samaara's village spawns share a template with her other quest appearances.
UPDATE `smart_scripts` SET `event_type`=10,`event_param1`=1,`event_param2`=20,
    `event_param3`=0,`event_param4`=0,`target_type`=7,`target_param1`=0,
    `comment`='Samaara - On player arrival at Embaari Village - Credit A Hero''s Welcome'
WHERE `entryorguid`=75005 AND `source_type`=0 AND `id`=0 AND `event_type`=60
  AND `action_type`=33 AND `action_param1`=80718 AND `target_type`=18;

-- These optional milestones describe points on Yrel's journey. Samaara cannot complete them for the player.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=75005 AND `source_type`=0 AND `id` BETWEEN 1 AND 8
  AND `event_type`=60 AND `action_type`=33 AND `action_param1`=`id`+80662 AND `target_type`=18;

INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (22,1,75005,0,0,31,0,4,0,0,0,0,'','Embaari arrival uses the actual player'),
       (22,1,75005,0,0,36,0,0,0,0,0,0,'','Embaari arrival requires a living player'),
       (22,1,75005,0,0,9,0,33075,0,0,0,0,'','Embaari arrival requires an incomplete A Hero''s Welcome'),
       (22,1,75005,0,0,23,1,6923,0,0,0,0,'','Embaari arrival only uses Samaara in the village')
ON DUPLICATE KEY UPDATE `Comment`=`conditions`.`Comment`;
