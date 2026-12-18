DELETE FROM `creature` WHERE `guid` = 362779 AND `id` = 54313 AND `map` = 1;

UPDATE `creature_template` SET `ScriptName` = 'npc_nordrassil_summit_thrall' WHERE `entry` = 54313;
UPDATE `creature_template` SET `ScriptName` = 'npc_nordrassil_summit_camera' WHERE `entry` = 54309;

DELETE FROM `npc_text` WHERE `ID` = 54313;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES (54313, 1, 52965, 26972);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 54313 AND `OptionID` = 0;
INSERT INTO `gossip_menu_option` (`MenuID`, `OptionID`, `OptionNpc`, `OptionBroadcastTextID`, `VerifiedBuild`)
VALUES (54313, 0, 0, 52966, 26972);
