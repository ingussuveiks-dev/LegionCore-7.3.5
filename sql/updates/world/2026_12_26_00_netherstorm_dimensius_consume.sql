-- Bind Consume to the soldiers of the deployed Dimensius expedition.
START TRANSACTION;
SET @ultris_consume := (
    EXISTS (SELECT 1 FROM `creature_template` WHERE entry=19554 AND ScriptName='npc_netherstorm_dimensius' AND spell2=37422)
    AND NOT EXISTS (SELECT 1 FROM `conditions` WHERE SourceTypeOrReferenceId IN(13,17) AND SourceEntry=37422)
    AND NOT EXISTS (SELECT 1 FROM `spell_script_names` WHERE spell_id=37422)
);

INSERT INTO `conditions` (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
SELECT 13,1,37422,0,0,31,0,3,20984,0,0,0,'','Consume - Protectorate Defender' WHERE @ultris_consume=1
UNION ALL SELECT 13,1,37422,0,1,31,0,3,21783,0,0,0,'','Consume - Protectorate Regenerator' WHERE @ultris_consume=1
UNION ALL SELECT 13,1,37422,0,2,31,0,3,21805,0,0,0,'','Consume - Protectorate Avenger' WHERE @ultris_consume=1;

INSERT INTO `spell_script_names` (spell_id,ScriptName)
SELECT 37422,'spell_dimensius_consume_soldier' WHERE @ultris_consume=1;

SET @ultris_consume := NULL;
COMMIT;
