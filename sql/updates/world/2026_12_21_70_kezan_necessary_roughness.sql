-- Keep the static launcher from boarding the old vehicle during Necessary Roughness.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,48526,63151,0,0,9,0,24502,0,0,1,0,'','Kezan: Necessary Roughness uses its own Buccaneer'),
(18,48526,63151,0,0,28,0,24502,0,0,1,0,'','Kezan: keep the launcher available for old incomplete objective receipts');

UPDATE `creature_template` SET `ScriptName`='npc_steamwheedle_shark'
WHERE `entry`=37114 AND `AIName`='SmartAI' AND `ScriptName`='';

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(69993,'spell_kezan_footbomb_impact'),
(70016,'spell_kezan_buccaneer_boarding');
