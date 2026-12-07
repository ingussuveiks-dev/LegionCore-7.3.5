START TRANSACTION;

-- Restore both factions' tier-three Town Hall offers. The other
-- original visitor entries have no placement in these garrisons.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
    (91195,37780),(91195,37781),(91195,37782),(91195,37783),(91195,37784),(91195,37785),(91195,37786),(91195,37787),
    (89763,37789),(89763,37790),(89763,37791),(89763,37792),(89763,37793),(89763,37794),(89763,37795),(89763,37796);

INSERT IGNORE INTO `conditions`
    (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
     `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,
     `NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 19,0,`quest`,0,0,22,0,IF(`id`=91195,1153,1159),0,0,0,0,
       'condition_draenor_dungeon_daily','Draenor dungeon daily - current pair in a tier-three garrison'
FROM `creature_queststarter`
WHERE (`id`=91195 AND `quest` BETWEEN 37780 AND 37787)
   OR (`id`=89763 AND `quest` BETWEEN 37789 AND 37796);

COMMIT;
