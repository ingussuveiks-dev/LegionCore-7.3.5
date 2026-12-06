-- Legion 7.3.5: restore the two placed questgivers and keep their original receivers.
INSERT IGNORE INTO `gameobject_queststarter` (`id`, `quest`)
SELECT object.`entry`, quest.`ID`
FROM (SELECT 250536 AS `objectId`, 42445 AS `questId`, 107498 AS `receiverId`, 7541 AS `zoneId`
      UNION ALL SELECT 251425, 42857, 109631, 7558) route
JOIN `quest_template` quest ON quest.`ID` = route.`questId`
JOIN `gameobject_template` object ON object.`entry` = route.`objectId` AND object.`type` = 2
JOIN `creature_questender` receiver ON receiver.`quest` = quest.`ID` AND receiver.`id` = route.`receiverId`
WHERE EXISTS (SELECT 1 FROM `gameobject` spawn WHERE spawn.`id` = object.`entry`
    AND spawn.`map` = 1220 AND spawn.`zoneId` = route.`zoneId` AND spawn.`spawnMask` <> 0);

-- Cukkaw's introduction precedes both parallel objectives.
UPDATE `quest_template_addon`
SET `PrevQuestID` = 42444
WHERE `ID` IN (42445, 42446) AND `PrevQuestID` = 0;

-- Accept the final step only once both objectives have been turned in.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
 `NegativeCondition`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES (19, 0, 42447, 0, 0, 8, 0, 42445, 0, 0, 0, 0, '', 'Dances With Ravenbears - requires Nithogg''s Tribute'),
       (19, 0, 42447, 0, 0, 8, 0, 42446, 0, 0, 0, 0, '', 'Dances With Ravenbears - requires Singed Feathers');
