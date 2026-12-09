-- The cage flare keeps the player that opened it as its owner.
UPDATE `smart_scripts`
SET `target_type`=130
WHERE `entryorguid`=78991 AND `source_type`=0 AND `event_type`=8 AND `event_param1`=130873
  AND `target_type`=21 AND `target_param1`=5
  AND ((`id`=0 AND `action_type`=33 AND `action_param1`=79011) OR (`id`=2 AND `action_type`=1));
