-- Allow native spells only on the accepted classes and quests. Casting is tied to the event and vehicle.
UPDATE `spell_area`
SET `classmask`=2048,`quest_end_status`=8,`autocast`=0
WHERE `spell` IN (186671,189062) AND `area`=7768 AND `quest_start`=39247 AND `quest_end`=39247
 AND `aura_spell`=0 AND `racemask`=0 AND `classmask`=0 AND `active_event`=0 AND `gender`=2
 AND `quest_start_status`=8 AND `quest_end_status`=66 AND `autocast`=1;
INSERT IGNORE INTO `spell_area`
(`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`,`quest_end_status`)
VALUES (186671,7768,41119,41119,0,0,2048,0,2,0,8,8),(189062,7768,41119,41119,0,0,2048,0,2,0,8,8);

-- The Dalaran click starts the real existing scenario transfer. Credit waits for the passenger.
UPDATE `smart_scripts`
SET `link`=0,`action_type`=85,`action_param1`=186709
WHERE `entryorguid`=94321 AND `source_type`=0 AND `id`=0 AND `link`=1 AND `event_type`=73
 AND `action_type`=33 AND `action_param1`=94321 AND `target_type`=7;
DELETE FROM `smart_scripts`
WHERE `entryorguid`=94321 AND `source_type`=0 AND `id`=1 AND `link`=0 AND `event_type`=61
 AND `action_type`=85 AND `action_param1`=186709 AND `target_type`=7;

-- This shared clicker already has its SpellClick flag in its creature template.
DELETE FROM `npc_spellclick_spells`
WHERE `npc_entry`=94321 AND `spell_id`=186671 AND `cast_flags`=1 AND `user_type`=0 AND `add_npc_flag`=1;

-- EventObject 110 has source type 13. Keep 109 and the unrelated Dalaran branch.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=110 AND `SourceId`=10 AND `ElseGroup`=0
 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0 AND `ConditionValue1`=39247
 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0 AND `ScriptName`='';
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (22,1,110,13,0,9,0,39247,0,0,0,0,'','Felsoul Hold - active The Hunt'),
       (22,1,110,13,1,9,0,41119,0,0,0,0,'','Felsoul Hold - active alternate The Hunt'),
       (22,1,94321,0,1,9,0,41119,0,0,0,0,'','Dalaran bat - active alternate The Hunt');

-- The owning passenger starts the same 17-point path and its existing landing events.
UPDATE `creature_template` SET `ScriptName`='npc_felsoul_hunt_bat'
WHERE `entry`=94324 AND `VehicleId`=4275 AND `AIName`='SmartAI' AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (186671,'spell_felsoul_hunt_bat');
DELETE FROM `smart_scripts` WHERE `entryorguid`=94324 AND `source_type`=0 AND
 ((`id`=0 AND `link`=1 AND `event_type`=54 AND `action_type`=85 AND `action_param1`=46598 AND `target_type`=19 AND `target_param1`=94324)
 OR (`id`=1 AND `link`=0 AND `event_type`=61 AND `action_type`=53 AND `action_param1`=1 AND `action_param2`=94324 AND `target_type`=1));
