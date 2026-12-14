-- The personal Durotan receives the real Lieutenant Dilka death callback.
-- Send the resulting credit to his summoner even if combat moved down the shore.
UPDATE `smart_scripts` SET `target_type` = 23, `target_param1` = 0
WHERE `entryorguid` = 8169800 AND `source_type` = 9 AND `id` = 7
  AND `action_type` = 33 AND `action_param1` = 81699
  AND `target_type` = 21 AND `target_param1` = 15;

UPDATE `smart_scripts` SET `target_type` = 23, `target_param1` = 0
WHERE `entryorguid` = 8169801 AND `source_type` = 9 AND `id` = 0
  AND `action_type` = 33 AND `action_param1` = 81704
  AND `target_type` = 21 AND `target_param1` = 10;
