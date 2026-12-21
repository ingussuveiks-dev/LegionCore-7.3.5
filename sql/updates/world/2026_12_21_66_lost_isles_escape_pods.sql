-- Keep the authentic lock and shared consumable pod, but retire its unvalidated event and missing spell.
UPDATE `gameobject_template`
SET `Data1`=14001, `Data2`=0, `Data10`=0, `ScriptName`='go_lost_isles_escape_pod'
WHERE `entry`=195188 AND `type`=10 AND `Data0`=1690 AND `Data5`=1
  AND `Data1` IN (0,14001) AND `Data2` IN (0,195188) AND `Data10` IN (0,67474)
  AND `ScriptName` IN ('','go_lost_isles_escape_pod');

DELETE FROM `event_scripts` WHERE `id`=195188 AND `delay`=1 AND `datalong`=34748
  AND ((`command`=8 AND `datalong2`=0) OR (`command`=10 AND `datalong2`=15000))
  AND `dataint`=0 AND `x`=0 AND `y`=0 AND `z`=0 AND `o`=0;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (3365,'spell_lost_isles_escape_pod_opening');

-- INCOMPLETE | COMPLETE. Both branches retain flippers until leaving the area or handing in the quest.
INSERT IGNORE INTO `spell_area`
(`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`)
VALUES (68256,4720,14474,0,0,0,0,0,2,1,10,0), (68258,4720,14474,0,0,0,0,0,2,1,10,0);
