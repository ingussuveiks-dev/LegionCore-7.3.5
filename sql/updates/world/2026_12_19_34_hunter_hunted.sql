-- Bind the surviving Hunter: Hunted templates and native spells to the personal pursuit.
UPDATE `creature_template` SET `ScriptName`='npc_talador_hunted_garona'
WHERE `entry`=85134 AND COALESCE(`AIName`,'')='' AND COALESCE(`ScriptName`,'')='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(178041,'spell_talador_hunter_defeat'), (170076,'spell_talador_hunter_capture');

-- Cordana still ends 36006. Khadgar should only offer his later ring upgrade after that turn-in.
UPDATE `quest_template_addon` SET `PrevQuestID`=36006 WHERE `ID`=36007 AND `PrevQuestID`=0;
