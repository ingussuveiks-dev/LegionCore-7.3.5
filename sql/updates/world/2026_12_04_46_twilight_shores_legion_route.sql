START TRANSACTION;

-- Legion replaced the Cataclysm investigation in Stormwind with the direct Anduin handoff.
INSERT IGNORE INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
    (1,26960,0,'','','Removed in Legion: My Son, the Prince'),
    (1,26975,0,'','','Removed in Legion: Rallying the Fleet'),
    (1,26977,0,'','','Removed in Legion: Twilight Investigation'),
    (1,26997,0,'','','Removed in Legion: The Usual Suspects'),
    (1,27038,0,'','','Removed in Legion: Missing Parts'),
    (1,27044,0,'','','Removed in Legion: Peasant Problems'),
    (1,27060,0,'','','Removed in Legion: Unholy Cow'),
    (1,27064,0,'','','Removed in Legion: He''s Holding Out on Us'),
    (1,28807,0,'','','Removed in Legion: Expert Opinion'),
    (1,27072,0,'','','Removed in Legion: The Old Barracks'),
    (1,27092,0,'','','Removed in Legion: Cataclysm in the Catacombs'),
    (1,27106,0,'','','Removed in Legion: A Villain Unmasked');

UPDATE `quest_template` SET `RewardNextQuest`=28238 WHERE `ID`=28716 AND `RewardNextQuest`=26960;
UPDATE `quest_template_addon` SET `NextQuestID`=28238 WHERE `ID`=28716 AND `NextQuestID`=26960;
UPDATE `quest_template_addon` SET `PrevQuestID`=28716 WHERE `ID`=28238 AND `PrevQuestID`=27106;

-- Reuse King Anduin's existing local phase when this Alliance introduction requires him.
INSERT IGNORE INTO `phase_definitions` (`zoneId`,`entry`,`phasemask`,`phaseId`,`flags`,`comment`)
    VALUES (1519,1251,0,'7003',0,'Twilight Shores: King Anduin for the level 84 introduction');
INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (23,1519,1251,0,0,6,0,469,0,0,0,0,'','Twilight Shores: Alliance hero reports to Anduin'),
    (23,1519,1251,0,0,28,0,28716,0,0,0,0,'','Twilight Shores: completed Hero''s Call'),
    (23,1519,1251,0,1,6,0,469,0,0,0,0,'','Twilight Shores: Alliance hero returns to Anduin'),
    (23,1519,1251,0,1,8,0,28716,0,0,0,0,'','Twilight Shores: turned in Hero''s Call'),
    (23,1519,1251,0,1,8,0,28238,0,0,1,0,'','Twilight Shores: first handoff remains outstanding'),
    (18,50262,93320,0,0,28,0,28832,0,0,0,0,'','Twilight Shores: seaplane for the accepted Highbank journey');

-- Restore Fargo and the clickable dock aircraft at their original harbor positions.
INSERT IGNORE INTO `creature`
    (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
    (910934,44806,0,1519,4411,1,1,-8543.59,1268.99,4.62654,5.32325,300),
    (910935,50262,0,1519,4411,1,1,-8547.19,1273.76,-0.972512,0.802851,300);
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216 WHERE `entry`=50262 AND `VehicleId`=0;
UPDATE `creature_template` SET `ScriptName`='npc_twilight_shores_seaplane'
    WHERE `entry`=50266 AND `VehicleId`=1415 AND `ScriptName`='';
INSERT IGNORE INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES (50262,93320,3,0);
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (93320,'spell_twilight_shores_launch');

INSERT IGNORE INTO `creature_text`
    (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
    (50286,0,0,'Yep! Off we go.',12,0,100,50009,'Fargo: departure'),
    (50286,1,0,'Easy ... does it...',12,0,100,50010,'Fargo: takeoff'),
    (50286,2,0,'Right then. I hate long plane rides.',12,0,100,50011,'Fargo: acceleration'),
    (50286,3,0,'Whatever yeh do... Don''t. Black. Out!',12,0,100,50012,'Fargo: transfer');

-- Actual summon and transfer destinations retained in the local 5.4.8 data.
INSERT IGNORE INTO `spell_target_position`
    (`id`,`target_map`,`target_position_x`,`target_position_y`,`target_position_z`,`target_orientation`) VALUES
    (93320,0,-8546.81,1273.95,-0.13,0.731991),
    (93390,0,-4947.77,-6707.57,14.637,5.34462);
UPDATE `creature` SET `position_x`=-4946.82,`position_y`=-6704.63,`position_z`=15.1241,`orientation`=5.34071
    WHERE `guid`=152921 AND `id`=49022 AND `map`=0 AND `position_x` BETWEEN -4924.83 AND -4924.81;

COMMIT;
