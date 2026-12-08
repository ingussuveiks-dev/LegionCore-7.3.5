-- Restore the Paladin's Acherus visit using the original quest spells and actors.
START TRANSACTION;

UPDATE `quest_template_addon` SET `AllowableClasses`=2 WHERE `ID`=43687 AND `AllowableClasses`=0;
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (90259,43687);

INSERT IGNORE INTO `creature_template`
    (`entry`,`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,`npcflag`,
     `unit_flags`,`WorldEffects`,`PassiveSpells`,`ScriptName`)
VALUES
    (112490,110,110,6,6,35,0,768,'','',''),
    (112504,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112505,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112506,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112507,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112508,110,110,6,6,35,1,768,'','','WalkingInShadows::Guide'),
    (112509,110,110,6,6,35,0,768,'','',''),
    (112510,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112511,110,110,6,6,35,1,768,'','','WalkingInShadows::ReturnGuide'),
    (112578,110,110,6,6,35,0,768,'','','WalkingInShadows::VisitActor'),
    (112579,110,110,6,6,35,0,768,'','','');

INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`)
VALUES
    (18723,8,0,'I need to fly to Acherus at once.',121356),
    (21508,0,0,'Let''s get moving.',121364),
    (21508,1,0,'Please take us back to Dalaran.',121452);

INSERT IGNORE INTO `smart_scripts`
    (`entryorguid`,`source_type`,`id`,`event_type`,`event_chance`,`event_param1`,`event_param2`,
     `action_type`,`action_param1`,`target_type`,`comment`)
VALUES (96813,0,12,62,100,18723,8,85,223962,7,'Aludane Whitecloud - native Walking in Shadows flight');

INSERT IGNORE INTO `npc_spellclick_spells`
    (`npc_entry`,`spell_id`,`cast_flags`,`user_type`,`add_npc_flag`)
VALUES (112510,223976,1,0,1),(112578,224108,1,0,1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,43687,0,0,2,0,139624,1,0,0,0,'','Walking in Shadows - carried Shard of Darkness'),
    (19,0,43687,0,0,22,0,0,0,0,0,0,'','Walking in Shadows - Eastern Kingdoms Sanctum of Light'),
    (19,0,43687,0,0,23,0,7638,0,0,0,0,'','Walking in Shadows - Sanctum of Light'),
    (15,18723,8,0,0,9,0,43687,0,0,0,0,'','Aludane - Walking in Shadows active'),
    (15,18723,8,0,0,2,0,139624,1,0,0,0,'','Aludane - carried Shard of Darkness'),
    (13,1,224099,0,0,31,0,3,112510,0,0,0,'','Darion - channel into the Shard of Darkness'),
    (13,1,224100,0,0,31,0,3,112510,0,0,0,'','Whitemane - channel into the Shard of Darkness'),
    (13,1,224101,0,0,31,0,3,112510,0,0,0,'','Nazgrim - channel into the Shard of Darkness'),
    (13,1,224104,0,0,31,0,3,112510,0,0,0,'','Trollbane - channel into the Shard of Darkness');

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES
    (223962,'WalkingInShadows::Flight'),(224109,'WalkingInShadows::Flight'),
    (223976,'WalkingInShadows::PlaceShard'),(224108,'WalkingInShadows::TakeHeart'),
    (224099,'WalkingInShadows::ChannelTarget'),(224100,'WalkingInShadows::ChannelTarget'),
    (224101,'WalkingInShadows::ChannelTarget'),(224104,'WalkingInShadows::ChannelTarget'),
    (224099,'WalkingInShadows::ChannelExpiry'),(224100,'WalkingInShadows::ChannelExpiry'),
    (224101,'WalkingInShadows::ChannelExpiry'),(224104,'WalkingInShadows::ChannelExpiry');

COMMIT;
