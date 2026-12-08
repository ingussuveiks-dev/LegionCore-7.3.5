-- Restore the Trueshot Lodge conversations preceding Dark Memento.
START TRANSACTION;

-- The original conversations need persistent, invisible receipts for each character.
INSERT IGNORE INTO `quest_template` (`ID`,`QuestLevel`,`Flags`,`RewardXPMultiplier`,`RewardMoneyMultiplier`,`LogTitle`)
VALUES
    (60093,0,1024,0,0,'Dark Memento: Moorgoth asked for help'),
    (60094,0,1024,0,0,'Dark Memento: Velonara received the roses'),
    (60095,0,1024,0,0,'Dark Memento: Moorgoth heard the reply');

UPDATE `quest_template_addon` SET `AllowableClasses`=4 WHERE `ID`=45392 AND `AllowableClasses`=0;
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (100452,45392);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`gossip_menu_id`=55120,`ScriptName`='DarkMemento::LodgeGossip'
WHERE `entry`=100633 AND `gossip_menu_id`=0 AND `AIName`='' AND `ScriptName`='';
UPDATE `creature_template` SET `npcflag`=`npcflag`|3,`gossip_menu_id`=55130,`ScriptName`='DarkMemento::LodgeGossip'
WHERE `entry`=100452 AND `gossip_menu_id`=0 AND `AIName`='' AND `ScriptName`='';

INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`)
VALUES (55120,1,115671),(55121,1,115673),(55122,1,115675),(55123,1,115678),(55124,1,115682),
       (55125,1,115693),(55126,1,115695),(55127,1,123273),(55128,1,115697),
       (55130,1,107649),(55131,1,115687),(55132,1,115689),(55133,1,115691);

INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`)
VALUES (55120,55120),(55120,55125),(55120,55127),(55121,55121),(55122,55122),(55123,55123),(55124,55124),
       (55126,55126),(55128,55128),(55130,55130),(55131,55131),(55132,55132),(55133,55133);

INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`,`OptionID`,`OptionNpc`,`OptionBroadcastTextID`,`ActionMenuID`)
VALUES
    (55120,0,0,115672,55121),(55120,1,1,123274,0),(55120,2,0,115694,55126),
    (55121,0,0,115674,55122),(55122,0,0,115676,55123),(55123,0,0,115679,55124),(55124,0,0,115702,0),
    (55126,0,0,115696,0),
    (55130,0,0,115684,55131),(55131,0,0,115688,55132),(55132,0,0,115690,55133),(55133,0,0,115698,0);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
     `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
    (14,55120,55120,0,0,8,0,60094,0,0,1,0,'','Moorgoth greets a Hunter before the roses are delivered'),
    (14,55120,55125,0,0,8,0,60094,0,0,0,0,'','Moorgoth asks for the reply after the roses are delivered'),
    (14,55120,55125,0,0,8,0,60095,0,0,1,0,'','Moorgoth has not heard the reply'),
    (14,55120,55127,0,0,8,0,60095,0,0,0,0,'','Moorgoth greets a Hunter after hearing the reply'),
    (15,55120,0,0,0,8,0,60093,0,0,1,0,'','First meeting with Moorgoth'),
    (15,55120,0,0,0,8,0,45392,0,0,1,0,'','A Hunter who already delivered the hood can browse directly'),
    (15,55120,0,0,0,15,0,4,0,0,0,0,'','First meeting is a Hunter story'),
    (15,55120,1,0,0,8,0,60093,0,0,0,0,'','Moorgoth opens his shop after asking for help'),
    (15,55120,1,0,1,8,0,45392,0,0,0,0,'','Moorgoth retains the shop for previously rewarded Hunters'),
    (15,55120,2,0,0,8,0,60094,0,0,0,0,'','Tell Moorgoth how Velonara received the roses'),
    (15,55120,2,0,0,8,0,60095,0,0,1,0,'','Do not repeat the report'),
    (15,55130,0,0,0,8,0,60093,0,0,0,0,'','Speak to Velonara after Moorgoth asks for help'),
    (15,55130,0,0,0,8,0,60094,0,0,1,0,'','Do not offer roses twice'),
    (15,55130,0,0,0,2,0,3420,13,0,0,0,'','Carry all thirteen roses'),
    (19,0,45392,0,0,8,0,60095,0,0,0,0,'','Dark Memento opens after the reply to Moorgoth'),
    (19,0,45392,0,0,22,0,1220,0,0,0,0,'','Dark Memento is offered in the Broken Isles'),
    (19,0,45392,0,0,23,0,7877,0,0,0,0,'','Dark Memento is offered at Trueshot Lodge'),
    (25,100633,3420,0,0,8,0,60093,0,0,0,0,'','Black Roses are for Hunters who heard Moorgoth out'),
    (25,100633,3420,0,0,15,0,4,0,0,0,0,'','Black Roses from Moorgoth are part of the Hunter story'),
    (25,100633,3420,0,1,8,0,45392,0,0,0,0,'','Previously rewarded Hunters retain the ordinary stock'),
    (25,100633,3420,0,1,15,0,4,0,0,0,0,'','Previously rewarded Hunter may buy Black Roses'),
    (25,100633,143663,0,0,8,0,45392,0,0,0,0,'','Dark Ranger Hood requires the original quest reward'),
    (25,100633,143663,0,0,15,0,4,0,0,0,0,'','Moorgoth offers the appearance to Hunters');

COMMIT;
