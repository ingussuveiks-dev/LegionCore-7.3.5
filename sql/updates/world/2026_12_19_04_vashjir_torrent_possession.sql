-- Restore the native Torrent abilities and a single controlling seat for the attuned runestone.
UPDATE `creature_template` SET `VehicleId`=224,`spell1`=78968,`spell2`=78972,`spell3`=90677,`spell4`=79224,
`ScriptName`='npc_vashjir_possessed_torrent'
WHERE `entry`=42325 AND `VehicleId`=0 AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (79045,'spell_vashjir_attuned_runestone');

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
 `ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,3,78968,0,0,31,0,3,42280,0,0,0,'','Watery Doom - Twilight Devotees'),
(13,3,78968,0,1,31,0,3,42285,0,0,0,'','Watery Doom - Faceless Overseers'),
(13,2,78972,0,0,31,0,3,42280,0,0,0,'','Vortex - Twilight Devotees'),
(13,2,78972,0,1,31,0,3,42285,0,0,0,'','Vortex - Faceless Overseers'),
(13,3,79224,0,0,31,0,3,41658,0,0,0,'','Consume Essence - Ascendant of the Deeps');
