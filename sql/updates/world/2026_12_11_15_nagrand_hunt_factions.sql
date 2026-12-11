-- These Alliance hunts use the Telaari Station actors and Horde uses the Ring of Trials actors.
UPDATE `quest_template` SET `AllowableRaces`=824181837
WHERE `ID` IN(35337,35338,35350,35357) AND `AllowableRaces`=18446744073709551615;
UPDATE `quest_template` SET `AllowableRaces`=234881970
WHERE `ID` IN(35374,35375,35376,35378) AND `AllowableRaces`=18446744073709551615;
