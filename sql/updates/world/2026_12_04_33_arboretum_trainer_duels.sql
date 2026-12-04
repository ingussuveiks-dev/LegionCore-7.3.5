-- These trainer entries retain their authored combat spells and speech.
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_trainer_challenge'
WHERE `entry` IN(58506,58508,58509,58510,58511) AND `AIName`='SmartAI' AND `ScriptName`='';

-- Move admission, nonlethal credit and reset off the nearest-player actions.
DELETE FROM `smart_scripts`
WHERE `source_type`=0 AND
    ((`entryorguid` IN(58506,58508,58509,58510) AND `id` IN(0,1,2,3,4,5,6,9,10,11,12))
    OR (`entryorguid`=58511 AND `id` IN(0,1,2,3,4,5,6,8,9,10,11)));
DELETE FROM `smart_scripts`
WHERE `source_type`=9 AND `entryorguid` IN(5850600,5850800,5850900,5851000,5851100)
  AND `id`=0 AND `action_type`=2 AND `action_param1`=2591;

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,
    `ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,
    `ErrorTextId`,`ScriptName`,`Comment`)
SELECT 19,0,q.ID,0,0,g.CheckType,0,g.Value1,g.Value2,0,0,0,'',g.Detail
FROM `quest_template` q
CROSS JOIN (
    SELECT 5 AS CheckType,1271 AS Value1,192 AS Value2,'Trainer challenges require at least Revered' AS Detail
    UNION ALL SELECT 8,30142,0,'Trainer challenges require the cloud serpent hatching'
) g
WHERE q.ID BETWEEN 31717 AND 31721;

-- Qua-Ro's existing Conjure Image summon uses the scoped combat delegate.
UPDATE `creature_template` SET `ScriptName`='npc_arboretum_duel_image'
WHERE `entry`=66147 AND `ScriptName`='';
