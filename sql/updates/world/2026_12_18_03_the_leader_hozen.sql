-- Restore the personal Dooker Dome event without replacing the Ook of Dook's existing SmartAI.
UPDATE `creature_template` SET `ScriptName`='npc_dooker_dome_chomp' WHERE `entry`=59419;

DELETE FROM `creature_text` WHERE (`CreatureID`=60213 AND `GroupID`=1) OR (`CreatureID`=60188 AND `GroupID`=2);
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`BroadcastTextID`,`comment`) VALUES
(60213,1,0,'',12,0,100,60435,'The Leader Hozen - Brother Yakshoe prepares Tassle'),
(60188,2,0,'',14,0,100,60464,'The Leader Hozen - the Ook of Dook challenges the player');
