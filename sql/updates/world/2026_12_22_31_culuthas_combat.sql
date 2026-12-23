-- Culuthas's historical three-spell caster rotation is absent from the working template.
START TRANSACTION;

UPDATE `creature_template` AS c
SET c.`AIName`='SmartAI'
WHERE c.`entry`=20138 AND c.`AIName`='' AND c.`ScriptName`=''
    AND c.`spell1`=36402 AND c.`spell2`=37089 AND c.`spell3`=35373
    AND EXISTS (SELECT 1 FROM `creature` WHERE `guid`=25322 AND `id`=20138 AND `map`=530)
    AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (20138,-25322));

SET @restore_culuthas_combat := ROW_COUNT();

-- Use explicit phases for the mana transitions. Wait for in-flight casts before chaining spells.
INSERT INTO `smart_scripts` (
    `entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`,
    `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`)
SELECT 20138, 0, e.id, e.link, e.event_type, e.phase_mask, 100, e.flags,
    e.event_min, e.event_max, e.repeat_min, e.repeat_max, e.action_type, e.action_param1, 0, e.target_type, e.description
FROM (
    SELECT 0 AS id, 0 AS link, 1 AS event_type, 0 AS phase_mask, 513 AS flags,
        0 AS event_min, 0 AS event_max, 0 AS repeat_min, 0 AS repeat_max,
        21 AS action_type, 0 AS action_param1, 1 AS target_type, 'Culuthas - Out of Combat - Disable Combat Movement' AS description
    UNION ALL SELECT 1, 2, 4, 0, 1, 0, 0, 0, 0, 22, 1, 1, 'Culuthas - On Aggro - Enter Caster Phase'
    UNION ALL SELECT 2, 0, 61, 1, 512, 0, 0, 0, 0, 11, 37089, 2, 'Culuthas - On Aggro - Cast Chain Felfire'
    UNION ALL SELECT 3, 0, 9, 1, 0, 0, 40, 4500, 6000, 11, 37089, 2, 'Culuthas - Victim Within 40 Yards - Cast Chain Felfire'
    UNION ALL SELECT 4, 0, 9, 1, 0, 0, 30, 11000, 16000, 11, 35373, 5, 'Culuthas - Victim Within 30 Yards - Cast Shadowfury'
    UNION ALL SELECT 5, 6, 3, 1, 512, 0, 7, 0, 0, 21, 1, 1, 'Culuthas - At Most 7 Percent Mana - Enable Combat Movement'
    UNION ALL SELECT 6, 0, 61, 1, 512, 0, 0, 0, 0, 22, 2, 1, 'Culuthas - At Most 7 Percent Mana - Enter Low Mana Phase'
    UNION ALL SELECT 7, 0, 9, 1, 512, 35, 80, 0, 0, 21, 1, 1, 'Culuthas - Victim Between 35 and 80 Yards - Enable Combat Movement'
    UNION ALL SELECT 8, 0, 9, 1, 512, 5, 15, 0, 0, 21, 0, 1, 'Culuthas - Victim Between 5 and 15 Yards - Disable Combat Movement'
    UNION ALL SELECT 9, 0, 9, 1, 512, 0, 5, 0, 0, 21, 1, 1, 'Culuthas - Victim Within 5 Yards - Enable Combat Movement'
    UNION ALL SELECT 10, 0, 3, 2, 512, 15, 100, 100, 100, 22, 1, 1, 'Culuthas - Low Mana Phase Above Threshold - Return to Caster Phase'
    UNION ALL SELECT 11, 0, 9, 0, 0, 0, 30, 9000, 13000, 11, 36402, 6, 'Culuthas - Victim Within 30 Yards - Cast Sleep on Secondary Threat'
    UNION ALL SELECT 12, 0, 21, 0, 0, 0, 0, 0, 0, 78, 0, 1, 'Culuthas - On Reached Home - Rearm Combat Script'
) AS e
WHERE @restore_culuthas_combat=1;

SET @restore_culuthas_combat := NULL;
COMMIT;
