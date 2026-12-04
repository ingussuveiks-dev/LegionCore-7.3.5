-- The native item aura targets the original Gul'dan and belongs to the accepted quest.
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`) IN
    ((13,1,146915,0,0,31,0),(17,0,146915,0,0,9,0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
    `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,146915,0,0,31,0,3,73857,0,0,0,'','Guldan Soul Trap targets Guldan'),
(17,0,146915,0,0,9,0,33116,0,0,0,0,'','Guldan Soul Trap requires quest 33116');

UPDATE `creature_template` SET `ScriptName`='npc_gulvar_shadow_guldan' WHERE `entry`=73857 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_gulvar_shadow_razuun' WHERE `entry`=72793 AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(146915,'spell_gulvar_shadow_trap'),(146915,'aura_gulvar_shadow_trap');

-- Trigger 2104 already supplies custom entry 6669 and the native bubble geometry.
INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (6669,'at_gulvar_shadow_repulsor');

-- Publish the native field's player-entry callback without adding an automatic cast.
INSERT IGNORE INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (2104,6669,0,1,15,8,149120,'Guldan repulsor calls its player entry script');
