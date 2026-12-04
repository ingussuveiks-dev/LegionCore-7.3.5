-- The original Maintenance Tools offer the axe for the active quest. It is a
-- prerequisite for the native seat interaction, rather than a Legion objective.
START TRANSACTION;
UPDATE `gameobject_loot_template` SET `QuestRequired`=0,`Chance`=100
  WHERE `Entry`=35508 AND `Item`=62621 AND `QuestRequired`=1 AND `Reference`=0;

UPDATE `creature_template` SET `VehicleId`=1215,`ScriptName`='npc_uldum_wibson_mainframe'
  WHERE `entry`=46715 AND `VehicleId`=0 AND `ScriptName`='';

INSERT IGNORE INTO `conditions`
 (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,
  `ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
 (4,35508,62621,0,0,9,0,27778,0,0,0,0,'','Maintenance Axe: active Wibson quest'),
 (4,35508,62621,0,0,2,0,62621,1,1,1,0,'','Maintenance Axe: one tool per player'),
 (18,46715,43671,0,0,9,0,27778,0,0,0,0,'','Wibson mainframe: active quest'),
 (18,46715,43671,0,0,2,0,62621,1,0,0,0,'','Wibson mainframe: carry the Maintenance Axe'),
 (19,0,27778,0,0,8,0,27777,0,0,0,0,'','Hacking the Wibson: Core Access Codes previously rewarded');
COMMIT;
