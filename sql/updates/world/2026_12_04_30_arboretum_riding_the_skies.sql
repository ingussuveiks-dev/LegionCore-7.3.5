-- Elder Anli starts or restarts the personal ceremony for the accepted egg colour.
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_elder_anli' WHERE `entry`=58564 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_ceremony_windblade' WHERE `entry`=58594 AND `ScriptName`='';

-- Match the existing first-delivery order for legacy characters with several rewarded eggs.
-- The original Exalted, hatching and positive delivery prerequisites still apply.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
    `ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,30188,0,0,8,0,30139,0,0,1,0,'','Jade initiation requires no earlier azure delivery'),
    (19,0,31811,0,0,8,0,30139,0,0,1,0,'','Golden initiation requires no earlier azure delivery'),
    (19,0,31811,0,0,8,0,30140,0,0,1,0,'','Golden initiation requires no earlier jade delivery');
