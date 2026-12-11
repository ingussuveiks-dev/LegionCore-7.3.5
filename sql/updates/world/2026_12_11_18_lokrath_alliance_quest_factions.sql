-- These Lok-rath routes use Alliance questgivers and turn-ins.
UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID` IN (35069,35140,35141) AND `AllowableRaces`=18446744073709551615;
