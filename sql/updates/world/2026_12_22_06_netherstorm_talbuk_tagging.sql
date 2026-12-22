-- Preserve the tagger's native target selection and health aura state. Require the active quest and a fresh tag.
START TRANSACTION;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
(17,0,35771,0,0,9,0,10427,0,0,0,0,'','Talbuk Tagger - an active Creatures of the Eco-Domes attempt'),
(17,0,35771,0,0,36,1,0,0,0,0,0,'','Talbuk Tagger - living target'),
(17,0,35771,0,0,1,1,42648,0,0,1,0,'','Talbuk Tagger - target has not been tagged'),
(22,4,20610,0,0,9,0,10427,0,0,0,0,'','Talbuk Doe tag hit requires the active quest'),
(22,4,20610,0,0,36,1,0,0,0,0,0,'','Talbuk Doe must still be alive on tag hit'),
(22,4,20610,0,0,1,1,42648,0,0,1,0,'','Talbuk Doe can be tagged once'),
(22,3,20777,0,0,9,0,10427,0,0,0,0,'','Talbuk Sire tag hit requires the active quest'),
(22,3,20777,0,0,36,1,0,0,0,0,0,'','Talbuk Sire must still be alive on tag hit'),
(22,3,20777,0,0,1,1,42648,0,0,1,0,'','Talbuk Sire can be tagged once')
ON DUPLICATE KEY UPDATE `SourceEntry`=`conditions`.`SourceEntry`;

-- Cast the original group credit on the actual item user before the invoker can change.
UPDATE `smart_scripts`
SET `link`=5, `event_flags`=`event_flags` | 1, `action_type`=11, `action_param1`=40347, `action_param2`=18,
    `target_type`=7, `comment`='Talbuk - On successful tag hit - Invoker casts native credit on self'
WHERE `source_type`=0 AND `event_type`=8 AND `event_param1`=35771 AND `action_type`=80
  AND ((`entryorguid`=20610 AND `id`=3 AND `action_param1`=2061000)
    OR (`entryorguid`=20777 AND `id`=2 AND `action_param1`=2077700));

INSERT INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`)
VALUES
(20610,0,5,6,61,100,11,42648,2,1,'Talbuk Doe - Tag linked action - Apply sleeping aura'),
(20610,0,6,7,61,100,18,386,0,1,'Talbuk Doe - Tag linked action - Protect sleeping animal'),
(20610,0,7,0,61,100,41,8000,0,1,'Talbuk Doe - Tag linked action - Despawn after sleep'),
(20777,0,5,6,61,100,11,42648,2,1,'Talbuk Sire - Tag linked action - Apply sleeping aura'),
(20777,0,6,7,61,100,18,386,0,1,'Talbuk Sire - Tag linked action - Protect sleeping animal'),
(20777,0,7,0,61,100,41,8000,0,1,'Talbuk Sire - Tag linked action - Despawn after sleep')
ON DUPLICATE KEY UPDATE `id`=`smart_scripts`.`id`;

SET @talbuk_doe_callers := (SELECT COUNT(*) FROM `smart_scripts` WHERE `action_type`=80 AND `action_param1`=2061000);
SET @talbuk_sire_callers := (SELECT COUNT(*) FROM `smart_scripts` WHERE `action_type`=80 AND `action_param1`=2077700);
DELETE FROM `smart_scripts` WHERE `source_type`=9 AND
    ((`entryorguid`=2061000 AND @talbuk_doe_callers=0) OR (`entryorguid`=2077700 AND @talbuk_sire_callers=0));

COMMIT;
