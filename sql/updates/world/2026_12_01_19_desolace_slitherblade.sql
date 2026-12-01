-- Replace the unrestricted cast and Servant credits with the original disguise and per-recipient native death checks.
DELETE FROM `spell_linked_spell` WHERE `spell_trigger`=68167 AND `spell_effect`=68165 AND `type`=0;
DELETE FROM `spell_linked_spell` WHERE `type`=0 AND ((`spell_trigger`=68086 AND `spell_effect`=68121) OR (`spell_trigger`=-68086 AND `spell_effect`=-68121) OR (`spell_trigger`=68210 AND `spell_effect` IN (-68086,-68165)));
INSERT INTO `spell_linked_spell` (`spell_trigger`,`spell_effect`,`type`,`comment`) VALUES
(68086,68121,0,'Male Slitherblade disguise applies Naga Breath'),
(-68086,-68121,0,'Removing male Slitherblade disguise removes Naga Breath'),
(68210,-68086,0,'Mystery Solved removes the male Slitherblade disguise'),
(68210,-68165,0,'Mystery Solved removes the female Slitherblade disguise');

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_desolace_slitherblade_charm','spell_desolace_slitherblade_disguise','spell_desolace_naga_breath');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(68167,'spell_desolace_slitherblade_charm'),
(68086,'spell_desolace_slitherblade_disguise'),
(68165,'spell_desolace_slitherblade_disguise'),
(68121,'spell_desolace_naga_breath');

DELETE FROM `smart_scripts` WHERE `entryorguid`=35842 AND `source_type`=0 AND `id`=0 AND `link`=0 AND `event_type`=6 AND `action_type`=33 AND `action_param1`=35843;
UPDATE `creature_template` SET `ScriptName`='npc_desolace_valishj' WHERE `entry`=35827 AND `ScriptName`='';

UPDATE `gossip_menu_option` SET `OptionBroadcastTextID`=50632 WHERE `MenuID`=10680 AND `OptionID`=1 AND `OptionBroadcastTextID`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10680 AND `SourceEntry`=1 AND `SourceId`=0 AND
    ((`ElseGroup`=0 AND `ConditionTypeOrReference`=8 AND `ConditionValue1`=14260) OR (`ElseGroup`=1 AND `ConditionTypeOrReference`=2 AND `ConditionValue1`=49064) OR `ScriptName`='condition_desolace_missing_slitherblade_charm');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceEntry`=35773 AND `SourceId`=0 AND `ScriptName`='condition_desolace_missing_slitherblade_charm';
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,10680,1,0,0,2,0,49064,1,1,1,0,'condition_desolace_missing_slitherblade_charm','Korrah only offers a genuinely missing charm in the active route'),
(22,4,35773,0,0,2,0,49064,1,1,1,0,'condition_desolace_missing_slitherblade_charm','Recheck the missing charm at actual selection');

-- Restore one rubble pile per surveyed fragment cluster. The four loose models are the spell's personal results.
UPDATE `gameobject_template` SET `ScriptName`='go_desolace_ancient_rubble' WHERE `entry`=195652 AND `ScriptName`='';
UPDATE `gameobject` SET `id`=195652 WHERE `map`=1 AND `guid` IN (54252,54255,54258,54261,54264,54267,54270,54273,54276,54279)
    AND `id` IN (195656,195657,195658,195659);
DELETE FROM `gameobject` WHERE `map`=1 AND `guid` BETWEEN 54252 AND 54281 AND `id` IN (195656,195657,195658,195659);

DELETE FROM `spell_script_names` WHERE `spell_id`=68182 AND `ScriptName`='spell_desolace_shatter_rubble';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (68182,'spell_desolace_shatter_rubble');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=68182 AND
    `ConditionTypeOrReference`=31 AND `ConditionValue1`=5 AND `ConditionValue2`=195652;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,68182,0,0,31,0,5,195652,0,0,0,'','Shatter Rubble selects the actual ancient rubble pile');
