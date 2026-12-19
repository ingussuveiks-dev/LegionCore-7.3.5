-- Waking the Beast leaves Duarn through the native 41605 choice.
INSERT IGNORE INTO `gossip_menu_option`
(`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`VerifiedBuild`) VALUES
(11525,2,0,'What are we waiting for? Let''s go!',41605,0,0,0,0,NULL,0,0);

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,11525,2,0,0,9,0,25922,0,0,0,0,'','Duarn offers the Alliance escape conversation to an active participant'),
(15,11525,2,0,0,41,0,25922,41531,1,1,0,'','The Alliance participant has not heard the final conversation'),
(15,11525,2,0,1,9,0,25996,0,0,0,0,'','Duarn offers the Horde escape conversation to an active participant'),
(15,11525,2,0,1,41,0,25996,41531,1,1,0,'','The Horde participant has not heard the final conversation'),
(18,41776,86358,0,0,41,0,25922,41531,1,0,0,'','Alliance Swiftfin click after the real Duarn conversation'),
(18,41776,86358,0,1,41,0,25996,41531,1,0,0,'','Horde Swiftfin click after the real Duarn conversation');

INSERT IGNORE INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextID`,`Comment`) VALUES
(41801,0,0,'',14,0,100,0,0,0,41601,'The Voice is free of the naga'),
(41801,1,0,'',14,0,100,0,0,0,41602,'The Voice urges the listener to escape'),
(41801,2,0,'',12,0,100,0,0,0,41603,'The Voice announces Erunak'),
(41801,3,0,'',12,0,100,0,0,0,41604,'The Voice reassures Erunak'),
(41788,0,0,'',12,0,100,0,0,0,41597,'Erunak made arrangements to escape'),
(41788,1,0,'',14,0,100,0,0,0,41598,'Erunak warns Duarn to leave'),
(41788,2,0,'',14,0,100,0,0,0,41599,'Erunak leads the listener outside'),
(41788,3,0,'',12,0,100,0,0,0,41600,'Erunak directs the listener to the seahorse');

INSERT IGNORE INTO `spell_target_position` (`ID`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
(77936,0,-6597.4,4269.5,-561.8,1.2),
(77959,0,-6595.10,4271.55,-562.728,4.2);

-- Historical vehicle 235 is absent from the Legion vehicle data. Template 39996
-- uses 1178 on the same display 32500. Seat 8687 rides the scripted route.
UPDATE `creature_template` SET `VehicleId`=1178,`ScriptName`='npc_vashjir_swiftfin_escape'
WHERE `entry` IN(41778,41785) AND `VehicleId`=0 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_vashjir_erunak_escape_guide' WHERE `entry`=41788 AND `ScriptName`='';
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=41776;
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (41776,86358,1,0);
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(77927,'spell_vashjir_swiftfin_launch'),(86358,'spell_vashjir_swiftfin_instruction');
