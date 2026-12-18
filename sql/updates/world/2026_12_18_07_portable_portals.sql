UPDATE `creature_template`
SET `npcflag` = `npcflag` | 1, `npcflag2` = `npcflag2` | 36, `gossip_menu_id` = 17424
WHERE `entry` IN (91577, 91582);

INSERT INTO `garrison_shipment` (`SiteID`, `ContainerID`, `NpcEntry`, `questReq`, `classReq`, `ShipmentID`, `comment`)
VALUES (2, 101, 91582, 0, 0, 204, 'Alliance Mage Tower - Apprentice Var''nath')
ON DUPLICATE KEY UPDATE `SiteID` = 2, `questReq` = 0, `classReq` = 0, `ShipmentID` = 204,
                        `comment` = 'Alliance Mage Tower - Apprentice Var''nath';
