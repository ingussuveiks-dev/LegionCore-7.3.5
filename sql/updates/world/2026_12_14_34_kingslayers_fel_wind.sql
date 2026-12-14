-- Use the authored Fel Wind volume and its stored direction and magnitude.
INSERT IGNORE INTO areatrigger_actions
    (entry, customEntry, id, moment, actionType, targetFlags, comment)
SELECT entry, customEntry, 0, 1, 6, 8, 'Kingslayers - apply Fel Wind on entering'
FROM areatrigger_template WHERE entry = 7337 AND spellId = 215125 AND customEntry = 11785
UNION ALL
SELECT entry, customEntry, 1, 34, 7, 8, 'Kingslayers - remove Fel Wind on leaving or cleanup'
FROM areatrigger_template WHERE entry = 7337 AND spellId = 215125 AND customEntry = 11785;
