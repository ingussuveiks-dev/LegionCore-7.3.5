-- The original daily quests use the assigned Jewelcrafting follower in a level-2 or level-3 shop.
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
 `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (19,0,37319,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order'),
 (19,0,37320,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order'),
 (19,0,37321,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order'),
 (19,0,37323,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order'),
 (19,0,37324,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order'),
 (19,0,37325,0,0,43,0,21,2,0,0,0,'condition_draenor_gem_boutique_order','Gem Boutique - assigned worker and current daily order');

-- Legion TDB 735.00 uses Garrison Resources in place of the old payment bags.
UPDATE `quest_template`
SET `RewardCurrencyID1`=824, `RewardCurrencyQty1`=250, `RewardItem1`=0, `RewardAmount1`=0
WHERE (`ID`,`RewardItem1`) IN ((37320,119195),(37321,119191),(37323,119191),(37324,119191),(37325,119191))
  AND `RewardAmount1`=1 AND `RewardCurrencyID1`=0 AND `RewardCurrencyQty1`=0;

-- The shop orders trade the required goods for the reward. These rows have no
-- additional source or drop items to preserve when turning them in.
UPDATE `quest_template` SET `FlagsEx`=`FlagsEx` & ~1
WHERE `ID` IN (37319,37320,37321,37323,37324,37325)
  AND `StartItem`=0 AND `ItemDrop1`=0 AND `ItemDrop2`=0 AND `ItemDrop3`=0 AND `ItemDrop4`=0;
