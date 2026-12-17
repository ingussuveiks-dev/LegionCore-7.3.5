-- Use the named Catapult ride spell for the single control seat and supply its native firing action.
DELETE FROM npc_spellclick_spells
WHERE npc_entry=43952 AND spell_id=46598 AND cast_flags=1 AND user_type=0;

UPDATE creature_template
SET spell1=82294
WHERE entry=43952 AND VehicleId=1009 AND spell1=0;

INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
    (18,43952,82261,0,0,9,0,26755,0,0,0,0,'condition_needlerock_catapult_seat','Earthen Catapult - active quest and open driver seat'),
    (13,3,82297,0,0,31,0,3,43954,0,0,0,'','Exploding Thunder Stone - Fungal Terror'),
    (13,3,82297,0,1,31,0,3,43960,0,0,0,'','Exploding Thunder Stone - Stone Trogg Reinforcement');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (82294,'spell_needlerock_catapult_fire'),(82297,'spell_needlerock_catapult_impact');
