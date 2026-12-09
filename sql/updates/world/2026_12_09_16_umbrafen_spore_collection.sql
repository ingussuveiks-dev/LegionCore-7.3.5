-- Fun with Fungus (34784): use the real Shimmershroom disguise to collect the native spore.
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (166018,'spell_umbrafen_gather_spore');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (18,82328,166018,0,0,9,0,34784,0,0,0,0,'','The collector still needs Volatile Spores'),
       (18,82328,166018,0,0,1,0,165892,0,0,0,0,'','The collector wears the Shimmershroom disguise');

-- A click packet also reaches SmartAI when its spell fails. Consume the spawn on actual credit instead.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=82328 AND `source_type`=0 AND `id`=0 AND `event_type`=73 AND `action_type`=41;
