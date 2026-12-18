-- Match the authored action bar from TDB 735.00. The local swimming rig has a controllable seat.
UPDATE `creature_template` SET `VehicleId`=738, `spell1`=78296, `spell3`=78297, `ScriptName`='npc_vashjir_dominated_shark'
WHERE `entry`=42013 AND `VehicleId`=0 AND `ScriptName`='' AND `spell1` IN (0,78296) AND `spell3` IN (0,78297);

-- Replace the orphaned nearby-player credit with the mounted shark's native passenger credit.
DELETE FROM `smart_scripts` WHERE `entryorguid`=41996 AND `source_type`=0 AND
((`id`=0 AND `link`=1 AND `event_type`=8 AND `event_param1`=78303 AND `action_type`=33 AND `action_param1`=42013 AND `target_type`=17)
OR (`id`=1 AND `link`=0 AND `event_type`=61 AND `action_type`=37 AND `target_type`=1));

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(78287,'spell_vashjir_orb_of_suggestion'),(78296,'spell_vashjir_eat_naga'),(78297,'spell_vashjir_shark_return');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,2,78290,0,0,31,0,3,42013,0,0,0,'','Ride Famished Shark targets the dominated vehicle'),
(13,1,78296,0,0,31,0,3,41996,0,0,0,'','Eat Naga targets a Clutch Zin''jatar Guardian'),
(13,1,78296,0,0,36,0,0,0,0,0,0,'','Eat Naga requires a living guardian');
