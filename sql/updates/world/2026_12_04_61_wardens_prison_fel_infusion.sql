-- Fel Infusion displays its native alternate-power bar through quest turn-in.
UPDATE `spell_area` SET `quest_end`=0, `quest_end_status`=0, `classmask`=2048
WHERE `spell`=133508 AND `area`=7814 AND `quest_start`=38689 AND `quest_end`=38689
  AND `quest_start_status`=10 AND `quest_end_status`=64 AND `classmask`=0 AND `autocast`=1;

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (133508, 'spell_warden_prison_fel_energy')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);
