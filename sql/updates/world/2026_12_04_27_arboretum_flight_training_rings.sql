-- Use the native 26972 training vehicles and ring actor.
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_training_mount', `npcflag`=`npcflag` | 16777216
    WHERE `entry` IN (58441,58442,58443) AND `VehicleId`=1998 AND `ScriptName`='';
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_training_ring' WHERE `entry`=58423 AND `ScriptName`='';

-- The native field and model are created by 110669/110671. Restore a usable bounded center volume.
UPDATE `areatrigger_template` SET `Radius`=7, `RadiusTarget`=7 WHERE `entry`=134 AND `spellId`=110669 AND `customEntry`=61 AND `Radius`=0;
INSERT IGNORE INTO `areatrigger_scripts` (`entry`,`ScriptName`) VALUES (61,'at_arboretum_training_ring');
INSERT IGNORE INTO `areatrigger_actions` (`entry`,`customEntry`,`id`,`moment`,`actionType`,`targetFlags`,`spellId`,`comment`)
VALUES (134,61,0,1,15,8,110668,'Cloud ring delegates the real crossing to its owner-bound script');
