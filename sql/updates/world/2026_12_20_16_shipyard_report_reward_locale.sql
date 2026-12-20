-- Keep the existing Russian dialogue in ruRU and use the existing English text as the default.
INSERT IGNORE INTO `quest_offer_reward_locale` (`ID`,`Locale`,`OfferRewardText`,`VerifiedBuild`)
SELECT `ID`,'ruRU',`RewardText`,`VerifiedBuild`
FROM `quest_offer_reward`
WHERE `ID`=39423 AND HEX(`RewardText`)='D09CD18B20D0B6D0B4D0B0D0BBD0B820D182D0B5D0B1D18F2C20D0BAD0BED0BCD0B0D0BDD0B4D0B8D1802E';

UPDATE `quest_offer_reward` AS `reward`
JOIN `quest_offer_reward_locale` AS `english` ON `english`.`ID`=`reward`.`ID` AND `english`.`Locale`='enUS'
SET `reward`.`RewardText`=`english`.`OfferRewardText`
WHERE `reward`.`ID`=39423 AND `english`.`OfferRewardText`<>''
  AND HEX(`reward`.`RewardText`)='D09CD18B20D0B6D0B4D0B0D0BBD0B820D182D0B5D0B1D18F2C20D0BAD0BED0BCD0B0D0BDD0B4D0B8D1802E';
