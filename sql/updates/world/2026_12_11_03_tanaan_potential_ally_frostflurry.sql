-- Admit the original ring-of-fire scene after the accepted quest's Frostflurry Focus is used.
DELETE FROM `spell_area`
WHERE `spell`=159942 AND `area` IN(7040,7129) AND `quest_start`=0 AND `quest_end`=34429
  AND `aura_spell`=0 AND `autocast`=1 AND `quest_start_status`=10 AND `quest_end_status`=74
  AND `racemask`=0 AND `classmask`=0 AND `gender`=2 AND `active_event`=0;

-- The original Frostflurry position is in Kargathar Proving Grounds (7040).
-- Keep a single dependent aura row so another variant cannot remove its scene during aura application.
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`)
VALUES (159904,7040,34427,0,0,0,0,0,2,0,8,0),
       (159904,7040,34478,0,0,0,0,0,2,0,8,0),
       (159942,7040,0,0,159904,0,0,0,2,1,0,0)
ON DUPLICATE KEY UPDATE `quest_end`=VALUES(`quest_end`), `autocast`=VALUES(`autocast`),
    `quest_start_status`=VALUES(`quest_start_status`), `quest_end_status`=VALUES(`quest_end_status`);

INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
    `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 17,0,159942,0,variant.`group`,9,0,variant.quest,0,0,0,0,'','Ring of Fire requires the accepted faction quest'
FROM (SELECT 0 AS `group`,34427 AS quest UNION ALL SELECT 1,34478) AS variant
WHERE NOT EXISTS (SELECT 1 FROM `conditions` AS present WHERE present.`SourceTypeOrReferenceId`=17
    AND present.`SourceGroup`=0 AND present.`SourceEntry`=159942 AND present.`SourceId`=0
    AND present.`ElseGroup`=variant.`group` AND present.`ConditionTypeOrReference`=9
    AND present.`ConditionTarget`=0 AND present.`ConditionValue1`=variant.quest AND present.`NegativeCondition`=0);
