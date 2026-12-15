-- EventObject 502 awards the 44041 approach credit in its only SmartAI row.
-- The original world data already pointed at a nonexistent second action.
UPDATE smart_scripts AS credit
LEFT JOIN smart_scripts AS next_event ON next_event.entryorguid = credit.entryorguid
    AND next_event.source_type = credit.source_type AND next_event.id = credit.link
SET credit.link = 0
WHERE credit.entryorguid = 502 AND credit.source_type = 13 AND credit.id = 0
    AND credit.link = 1 AND credit.event_type = 89 AND credit.action_type = 33
    AND credit.action_param1 = 113244 AND credit.target_type = 7 AND next_event.id IS NULL;
