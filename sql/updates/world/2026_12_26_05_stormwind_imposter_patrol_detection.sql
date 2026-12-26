-- Use the native 26972 detection visual on the established Stormwind City Patroller routes.
UPDATE `creature_addon` a
JOIN `creature` c ON c.`guid`=a.`guid`
JOIN `creature_template` t ON t.`entry`=c.`id`
SET a.`auras`=CONCAT_WS(' ',NULLIF(TRIM(a.`auras`),''),'221508')
WHERE c.`guid` IN (265133,265144,265150,265183,265262,265741,265903,265950,266017,266119)
  AND c.`id` IN (1976,37944) AND t.`ScriptName`='guard_generic'
  AND c.`map`=0 AND c.`zoneId`=1519 AND c.`MovementType`=2 AND a.`path_id`<>0
  AND CONCAT(' ',TRIM(COALESCE(a.`auras`,'')),' ') NOT LIKE '% 221508 %';
