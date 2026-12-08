-- Restore Al'Abas's introduction and the original Lamp of Al'Abas reward.
START TRANSACTION;

INSERT IGNORE INTO `quest_template_addon` (`ID`,`AllowableClasses`,`PrevQuestID`)
VALUES (47603,8,47592),(47604,8,47603),(47605,8,47604);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`)
VALUES (123087,47603),(123087,47604),(123087,47605);

UPDATE `creature_template` SET `gossip_menu_id`=55200,`ScriptName`='npc_alabas_lamp_genie'
WHERE `entry`=123087 AND `gossip_menu_id`=0 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`) VALUES (55200,1,133577);
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`) VALUES (55200,55200);

INSERT IGNORE INTO `npc_vendor` (`entry`,`slot`,`item`,`type`)
VALUES (103792,14,151197,1);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (19,0,47603,0,0,22,0,1220,0,0,0,0,'','AlAbas introduction - Broken Isles Dalaran'),
    (19,0,47603,0,0,23,0,8011,0,0,0,0,'','AlAbas introduction - Hall of Shadows'),
    (19,0,47603,0,0,2,0,151197,1,0,0,0,'','AlAbas introduction - carry the Polished Lamp'),
    (19,0,47604,0,0,22,0,1220,0,0,0,0,'','AlAbas partnership - Broken Isles Dalaran'),
    (19,0,47604,0,0,23,0,8011,0,0,0,0,'','AlAbas partnership - Hall of Shadows'),
    (19,0,47605,0,0,22,0,1220,0,0,0,0,'','Coins of Air introduction - Broken Isles Dalaran'),
    (19,0,47605,0,0,23,0,8011,0,0,0,0,'','Coins of Air introduction - Hall of Shadows'),
    (25,103792,151197,0,0,15,0,8,0,0,0,0,'','Griftah replacement Polished Lamp - Rogue'),
    (25,103792,151197,0,0,8,0,47592,0,0,0,0,'','Griftah replacement Polished Lamp - shining quest rewarded'),
    (25,103792,151197,0,0,8,0,47603,0,0,1,0,'','Griftah replacement Polished Lamp - introduction pending'),
    (25,103792,151197,0,0,2,0,151197,1,1,1,0,'','Griftah replacement Polished Lamp - no existing lamp');

COMMIT;
