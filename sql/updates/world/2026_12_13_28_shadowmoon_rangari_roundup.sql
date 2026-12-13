-- Nightmarsh Rangari from the Hellscream 6.x quest run.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnMask`,`phaseMask`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`) VALUES
(146980516,80378,1116,6719,7049,1,1,'',352.861,-658.533,-24.0903,5.41235,30),
(146980517,80387,1116,6719,7049,1,1,'',372.222,-730.311,-25.671,5.37431,30),
(146980518,80387,1116,6719,7049,1,1,'',307.668,-675.128,-25.8004,5.75916,30),
(146980519,80387,1116,6719,7049,1,1,'',409.064,-748.049,-25.6894,5.59304,30),
(146980520,80387,1116,6719,7049,1,1,'',509.639,-749.042,-25.1961,2.62947,30),
(146980521,80387,1116,6719,7049,1,1,'',355.764,-842.634,-24.7628,5.27465,30),
(146980522,80387,1116,6719,7049,1,1,'',290.694,-887.639,-25.7055,4.69671,30),
(146980523,80387,1116,6719,7049,1,1,'',475.193,-906.059,-25.5156,2.00633,30),
(146980524,80387,1116,6719,7049,1,1,'',522.036,-838.743,-25.0348,2.82536,30);

-- A click packet also reaches SmartAI when the spell-click row rejects the caster.
-- Validate the same actor and attempt at both entry points.
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
 `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
 `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
VALUES
 (18,80387,155071,0,0,32,0,16,0,0,0,0,'','Hidden Rangari - player clicks'),
 (18,80387,155071,0,0,9,0,34897,0,0,0,0,'','Hidden Rangari - active Rangari Roundup'),
 (18,80387,155071,0,0,35,0,1,5,4,0,0,'','Hidden Rangari - within interaction range'),
 (18,80387,155071,0,0,36,0,0,0,0,0,0,'','Hidden Rangari - living player'),
 (18,80387,155071,0,0,36,1,0,0,0,0,0,'','Hidden Rangari - living rescue target'),
 (22,1,80387,0,0,32,0,16,0,0,0,0,'','Hidden Rangari - player interaction'),
 (22,1,80387,0,0,9,0,34897,0,0,0,0,'','Hidden Rangari - active Rangari Roundup'),
 (22,1,80387,0,0,35,0,1,5,4,0,0,'','Hidden Rangari - within interaction range'),
 (22,1,80387,0,0,36,0,0,0,0,0,0,'','Hidden Rangari - living player'),
 (22,1,80387,0,0,36,1,0,0,0,0,0,'','Hidden Rangari - living rescue target');

UPDATE `smart_scripts` SET `event_flags`=`event_flags` | 1
WHERE `entryorguid`=80387 AND `source_type`=0 AND `id`=0 AND `event_type`=73
  AND `action_type`=33 AND `action_param1`=80387;
