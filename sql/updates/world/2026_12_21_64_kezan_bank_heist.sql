-- Both models have display 7605. The dormant pair sits at the historic main-floor vault positions.
UPDATE gameobject SET id = 195449, phaseMask = 15
WHERE (guid, id) IN ((63242, 195525), (63245, 195525))
  AND map = 648 AND zoneId = 4737 AND areaId = 4770 AND phaseMask = 1;

UPDATE gameobject_template SET ScriptName = 'go_kezan_bank_vault'
WHERE entry = 195449 AND type = 22 AND Data0 = 67555 AND AIName = '' AND ScriptName = '';
