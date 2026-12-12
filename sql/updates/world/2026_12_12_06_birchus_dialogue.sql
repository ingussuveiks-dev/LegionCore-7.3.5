START TRANSACTION;

UPDATE `creature_template`
SET `gossip_menu_id`=16662, `ScriptName`='npc_birchus_ambassador'
WHERE `entry`=81723 AND `gossip_menu_id`=16665 AND `AIName`='' AND `ScriptName`='';

UPDATE `gossip_menu_option`
SET `ActionMenuID`=CASE `MenuID` WHEN 16662 THEN 16664 WHEN 16664 THEN 16665 END
WHERE `MenuID` IN (16662,16664) AND `OptionID`=0 AND `ActionMenuID`=0;

COMMIT;
