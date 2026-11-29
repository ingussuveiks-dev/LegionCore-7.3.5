-- The revival window ends in its own list. Evade only moves these actors
-- home and does not reliably replay their respawn SmartAI row.
START TRANSACTION;
SET @tome_scope := (
    (SELECT COUNT(*) FROM `smart_scripts` WHERE `entryorguid` IN (617200,617700) AND `source_type`=9
        AND `id`=4 AND `link`=0 AND `action_type`=24 AND `event_param1`=120000 AND `event_param2`=120000)=2
    AND NOT EXISTS (SELECT 1 FROM `smart_scripts` WHERE `entryorguid` IN (617200,617700)
        AND `source_type`=9 AND `id` IN (5,6))
);

UPDATE `smart_scripts` SET `action_type`=11,`action_param1`=29266,`action_param2`=2,
    `comment`='After revival window - feign death again'
WHERE @tome_scope AND `entryorguid` IN (617200,617700) AND `source_type`=9 AND `id`=4;

INSERT INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_chance`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT actors.entry,9,actions.id,0,0,100,actions.action,actions.param,1,actions.description
FROM (SELECT 617200 entry UNION ALL SELECT 617700) actors
CROSS JOIN (
    SELECT 5 id,81 action,0 param,'After revival window - close questgiver flags' description
    UNION ALL SELECT 6,22,1,'After revival window - make Symbol of Life available again'
) actions
WHERE @tome_scope;
COMMIT;
