-- Legion TDB 735.00 records 200 Order Resources for each of these leveling bonus objectives.
UPDATE `quest_template`
SET `RewardCurrencyID1`=1220, `RewardCurrencyQty1`=200
WHERE `ID` IN (36811,37495,37779,37963,37965,38343,38372,38374,38442,
               38716,38748,38842,38939,39029,39119,39274,39317,39371,
               39393,39576,39998,40050,40111,40316,42373,42431,43241)
  AND `QuestType`=3 AND `QuestInfoID`=0 AND `AreaGroupID`<>0
  AND `RewardCurrencyID1`=0 AND `RewardCurrencyQty1`=0;
