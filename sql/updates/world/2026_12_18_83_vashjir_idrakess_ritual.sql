-- Restore the Overseer's TDB 735.00 position (343635) between the two historical Mistresses.
UPDATE `creature` SET `position_x`=-6577.76,`position_y`=3891.1,`position_z`=-300.154,`orientation`=5.23599,`spawntimesecs`=120
WHERE `guid`=161763 AND `id`=41731 AND `map`=0 AND `areaId`=4962
  AND ABS(`position_x`+6528.13)<0.05 AND ABS(`position_y`-3804.03)<0.05;

UPDATE `creature` SET `spawntimesecs`=120
WHERE `guid` IN (164197,164202) AND `id`=41795 AND `map`=0 AND `areaId`=4962 AND `spawntimesecs`=600;

UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_vashjir_overseer_idrakess'
WHERE `entry`=41731 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `AIName`='SmartAI',`ScriptName`='npc_vashjir_idrakess_mistress'
WHERE `entry`=41795 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `smart_scripts`
(`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,
 `event_param1`,`event_param2`,`event_param3`,`event_param4`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(41731,0,0,0,4,0,100,1,0,0,0,0,11,76892,0,2,'Overseer Idra''kess - Serpentine Lunge on aggro'),
(41731,0,1,0,0,0,100,0,5000,5000,14000,15000,11,81020,0,2,'Overseer Idra''kess - Heave'),
(41731,0,2,0,0,0,100,0,8000,8000,30000,30000,11,6507,0,1,'Overseer Idra''kess - Battle Roar'),
(41795,0,0,0,0,0,100,0,0,0,3400,4700,11,9672,64,2,'Idra''kess Mistress - Frostbolt'),
(41795,0,1,0,2,0,100,1,0,15,0,0,25,0,0,1,'Idra''kess Mistress - flee at 15 percent health'),
(41795,0,2,0,9,0,100,0,0,8,15000,25000,11,11831,0,1,'Idra''kess Mistress - Frost Nova in melee range'),
(41795,0,3,0,0,0,100,0,5000,8000,12000,12000,11,34812,0,2,'Idra''kess Mistress - Curse of Nazjatar'),
(41795,0,4,0,2,0,100,513,0,55,0,0,11,77841,2,1,'Idra''kess Mistress - personal sphere at 55 percent health');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,77899,0,0,31,0,3,41731,0,0,0,'','The death of a Mistress removes the Overseer sphere');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (77897,'spell_vashjir_remove_idrakess_sphere');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(41731,0,0,'',14,0,100,0,0,0,41559,'Overseer Idra''kess - the ritual nears completion'),
(41731,1,0,'',14,0,100,0,0,0,41560,'Overseer Idra''kess - ritual challenge'),
(41731,2,0,'',41,0,100,0,0,0,47598,'Overseer Idra''kess - slay the Mistresses'),
(41731,3,0,'',14,0,100,0,0,0,41562,'Overseer Idra''kess - the sphere breaks'),
(41731,4,0,'',14,0,100,0,0,0,41563,'Overseer Idra''kess - the sphere weakens'),
(41731,5,0,'',41,0,100,0,0,0,47599,'Overseer Idra''kess - Nespirah wakes'),
(41731,6,0,'',14,0,100,0,0,0,41561,'Overseer Idra''kess - death'),
(41731,7,0,'',14,0,100,0,0,0,41565,'Overseer Idra''kess - ritual wipe'),
(41731,8,0,'',14,0,100,0,0,0,41564,'Overseer Idra''kess - Nespirah turns against him');
