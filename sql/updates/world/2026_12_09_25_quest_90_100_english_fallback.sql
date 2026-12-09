-- Supply the English fallback for enabled, visible level 90–100 quests whose base title is missing.
START TRANSACTION;

CREATE TEMPORARY TABLE `missing_english_quest_fallback` (`ID` MEDIUMINT UNSIGNED PRIMARY KEY);
INSERT INTO `missing_english_quest_fallback` (`ID`)
SELECT q.`ID`
FROM `quest_template` q
JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
LEFT JOIN `disables` d ON d.`sourceType`=1 AND d.`entry`=q.`ID`
WHERE q.`MinLevel` BETWEEN 90 AND 100
  AND (q.`LogTitle` IS NULL OR q.`LogTitle`='') AND l.`LogTitle`<>''
  AND (q.`Flags` & 17408)=0 AND d.`entry` IS NULL
  AND (q.`StartItem`<>0
       OR EXISTS (SELECT 1 FROM `creature_queststarter` s WHERE s.`quest`=q.`ID`)
       OR EXISTS (SELECT 1 FROM `gameobject_queststarter` s WHERE s.`quest`=q.`ID`));

UPDATE `quest_template` q
JOIN `missing_english_quest_fallback` m ON m.`ID`=q.`ID`
JOIN `quest_template_locale` l ON l.`ID`=q.`ID` AND l.`locale`='enUS'
SET q.`LogTitle`=l.`LogTitle`,
    q.`LogDescription`=COALESCE(NULLIF(q.`LogDescription`,''),NULLIF(l.`LogDescription`,''),q.`LogDescription`),
    q.`QuestDescription`=COALESCE(NULLIF(q.`QuestDescription`,''),NULLIF(l.`QuestDescription`,''),q.`QuestDescription`),
    q.`AreaDescription`=COALESCE(NULLIF(q.`AreaDescription`,''),NULLIF(l.`AreaDescription`,''),q.`AreaDescription`),
    q.`PortraitGiverText`=COALESCE(NULLIF(q.`PortraitGiverText`,''),NULLIF(l.`PortraitGiverText`,''),q.`PortraitGiverText`),
    q.`PortraitGiverName`=COALESCE(NULLIF(q.`PortraitGiverName`,''),NULLIF(l.`PortraitGiverName`,''),q.`PortraitGiverName`),
    q.`PortraitTurnInText`=COALESCE(NULLIF(q.`PortraitTurnInText`,''),NULLIF(l.`PortraitTurnInText`,''),q.`PortraitTurnInText`),
    q.`PortraitTurnInName`=COALESCE(NULLIF(q.`PortraitTurnInName`,''),NULLIF(l.`PortraitTurnInName`,''),q.`PortraitTurnInName`),
    q.`QuestCompletionLog`=COALESCE(NULLIF(q.`QuestCompletionLog`,''),NULLIF(l.`QuestCompletionLog`,''),q.`QuestCompletionLog`);

UPDATE `quest_objectives` o
JOIN `missing_english_quest_fallback` m ON m.`ID`=o.`QuestID`
JOIN `quest_objectives_locale` l ON l.`ID`=o.`ID` AND l.`QuestId`=o.`QuestID`
    AND l.`StorageIndex`=o.`StorageIndex` AND l.`locale`='enUS'
SET o.`Description`=l.`Description`
WHERE (o.`Description` IS NULL OR o.`Description`='') AND l.`Description`<>'';

DROP TEMPORARY TABLE `missing_english_quest_fallback`;
COMMIT;
