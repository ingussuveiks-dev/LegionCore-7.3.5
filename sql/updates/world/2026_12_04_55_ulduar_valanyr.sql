START TRANSACTION;

INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`)
VALUES (64184,'spell_ulduar_throw_valanyr');

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES (1,33288,45897,0,0,9,0,13629,0,0,0,0,'condition_ulduar_reforged_valanyr','Reforged Hammer: Yogg-Saron received the shards during this encounter');

COMMIT;
