-- The original escort summons these bosses. Remove only the two duplicate normal-mode placements.
START TRANSACTION;

DELETE FROM `creature`
WHERE `map`=560 AND `spawnMask`=2
  AND ((`guid`=146738608 AND `id`=17862) OR (`guid`=146738943 AND `id`=18096));

COMMIT;
