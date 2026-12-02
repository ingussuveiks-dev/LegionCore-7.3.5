-- King of the Mountain. Use the same native summon direction for both factions.
START TRANSACTION;

UPDATE `npc_spellclick_spells` SET `cast_flags`=1
WHERE `npc_entry`=31770 AND `spell_id`=59654 AND `cast_flags`=0;

INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,31770,59654,0,0,9,0,13283,0,0,0,0,'','Thunderbomb Jumpbot: active Horde quest'),
(18,31770,59654,0,0,8,0,13283,0,0,1,0,'','Thunderbomb Jumpbot: quest not already rewarded'),
(18,31736,59592,0,0,31,0,4,0,0,0,0,'','Geargrinder Jumpbot: player click'),
(18,31770,59654,0,0,31,0,4,0,0,0,0,'','Thunderbomb Jumpbot: player click'),
(16,0,31785,0,0,23,0,4513,0,0,0,0,'','Thunderbomb Jumpbot: dismount outside Ymirheim'),
(17,0,59643,0,0,30,0,193565,10,0,0,0,'','Horde standard: near the summit skulls'),
(13,1,4338,0,0,31,0,3,23837,0,0,0,'','Alliance standard: summit marker'),
(13,1,59643,0,0,31,0,3,23837,0,0,0,'','Horde standard: summit marker');

INSERT IGNORE INTO `vehicle_template_accessory`
(`EntryOrAura`,`accessory_entry`,`seat_id`,`minion`,`description`,`summontype`,`summontimer`) VALUES
(31784,31801,1,1,'Geargrinder Jumpbot: rocket',6,30000),
(31785,31801,1,1,'Thunderbomb Jumpbot: rocket',6,30000);

INSERT IGNORE INTO `creature_template_addon` (`entry`,`bytes2`,`auras`) VALUES
(31784,1,'4341'),(31785,1,'4341');

INSERT IGNORE INTO `spell_proc` (`spellId`,`typeMask`,`spellTypeMask`,`spellPhaseMask`) VALUES
(4341,4096,1,1);

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(4336,'spell_q13280_13283_jump_jets');

COMMIT;
