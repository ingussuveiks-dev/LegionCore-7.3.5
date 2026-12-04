START TRANSACTION;

UPDATE `creature_template` SET `ScriptName`='npc_elementium_depths_earth_rune'
    WHERE `entry`=46671 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
    (19,0,27744,0,0,8,0,27720,0,0,0,0,'','Rune Ruination: Alliance ride rewarded'),
    (19,0,27744,0,1,8,0,28885,0,0,0,0,'','Rune Ruination: Horde ride rewarded');

UPDATE `gameobject_template` SET `data10`=86946 WHERE `entry`=206312 AND `type`=10 AND `data10`=86947;
UPDATE `gameobject_template` SET `data10`=86945 WHERE `entry`=206313 AND `type`=10 AND `data10`=86947;
UPDATE `gameobject_template` SET `data10`=86955 WHERE `entry`=206314 AND `type`=10 AND `data10`=86947;
UPDATE `gameobject_template` SET `ScriptName`='go_elementium_depths_rune'
    WHERE `entry` IN (206312,206313,206314) AND `type`=10 AND `data1`=27744 AND `ScriptName`='';
UPDATE `gameobject_template` SET `data3`=1000
    WHERE `entry` IN (206312,206313,206314) AND `type`=10 AND `data1`=27744 AND `data3`=1;

COMMIT;
