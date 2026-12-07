-- Conversation 2315 ends at 35562 + 4966 (26972 voice) + 1000 (native line hold).
-- The loader sums both actors' duration contributions and adds its standard 5000 ms grace.
START TRANSACTION;

UPDATE `conversation_creature`
SET `duration`=CASE `id` WHEN 0 THEN 41528 ELSE 0 END
WHERE `entry`=2315 AND ((`id`=0 AND `creatureId`=107554) OR (`id`=1 AND `creatureId`=107602))
  AND `duration`=5608;

-- Keep the actual Nazgrim passenger present until the conversation's playback budget ends.
UPDATE `smart_scripts`
SET `action_param1`=46528
WHERE `entryorguid`=107597 AND `source_type`=0 AND `id`=2 AND `event_type`=61
  AND `action_type`=41 AND `action_param1`=30000;

COMMIT;
