DELETE FROM smart_scripts
WHERE entryorguid = 35558 AND source_type = 0 AND id = 1 AND link = 0
    AND event_type = 6 AND action_type = 56 AND action_param1 = 48780 AND action_param2 = 1 AND target_type = 7;

UPDATE quest_template
SET ItemDrop1 = 48780, ItemDropQuantity1 = 1
WHERE ID = 14209 AND ItemDrop1 = 0 AND ItemDropQuantity1 = 0;
