-- Restore the usable 7.3.5 panel at its archived placement using the
-- existing Kezan panel spawn. Both panel templates use display 356.
UPDATE gameobject
SET id = 201736, position_x = -8422.51, position_y = 1325.68, position_z = 101.916,
    orientation = 4.67748, rotation0 = 0, rotation1 = 0, rotation2 = 0.719341, rotation3 = -0.694658
WHERE guid = 63315 AND id = 202850 AND map = 648 AND zoneId = 4737 AND areaId = 4765;

UPDATE gameobject_template SET ScriptName = 'go_kezan_447_panel'
WHERE entry = 201736 AND type = 22 AND Data0 = 70253 AND ScriptName = '';

UPDATE gameobject_template SET ScriptName = 'go_kezan_447_appliance'
WHERE (entry, Data10) IN ((201735, 70197), (201733, 70238), (201734, 70245))
  AND type = 10 AND Data1 = 14125 AND ScriptName = '';

UPDATE creature_template SET ScriptName = 'npc_kezan_447_gasbot'
WHERE entry = 37598 AND ScriptName = '' AND AIName = '';

UPDATE quest_template SET StartScript = 0 WHERE ID = 14125 AND StartScript = 14125;
DELETE FROM quest_start_scripts WHERE id = 14125 AND delay = 0 AND command = 8
  AND datalong = 37598 AND datalong2 = 0 AND dataint = 0;
