-- See Raptor (26359/26773). The ritual uses the existing Legion broadcast
-- texts, summoned actors and spell effects. Positions 79834/79845 are from
-- the Cataclysm spell-target archive. Layout 916 is the existing vision seat.
START TRANSACTION;

SET @lashtail_vision_old := (
    (SELECT COUNT(*) FROM creature_template WHERE entry IN(42812,44017) AND gossip_menu_id=0 AND ScriptName='' AND AIName='')=2
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=42840 AND VehicleId=0 AND AIName='' AND ScriptName='')
    AND EXISTS (SELECT 1 FROM creature_template WHERE entry=42842 AND VehicleId=0 AND AIName='' AND ScriptName='')
    AND (SELECT COUNT(*) FROM creature WHERE (id=42812 AND guid=144979 OR id=44017 AND guid=343678) AND map=0)=2
    AND NOT EXISTS (SELECT 1 FROM gossip_menu_option WHERE MenuID IN(42752,50738))
    AND NOT EXISTS (SELECT 1 FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup IN(42752,50738))
    AND NOT EXISTS (SELECT 1 FROM spell_script_names WHERE spell_id=79834)
    AND NOT EXISTS (SELECT 1 FROM spell_target_position WHERE id IN(79834,79845))
    AND NOT EXISTS (SELECT 1 FROM creature_text WHERE CreatureID=42842 AND GroupID BETWEEN 0 AND 3)
);

UPDATE creature_template
SET gossip_menu_id=CASE entry WHEN 42812 THEN 42752 ELSE 50738 END, ScriptName='npc_lashtail_ritual_priestess'
WHERE @lashtail_vision_old AND entry IN(42812,44017);

UPDATE creature_template SET VehicleId=916
WHERE @lashtail_vision_old AND entry=42840;

INSERT INTO gossip_menu_option (MenuID, OptionID, OptionNpc, OptionText, OptionBroadcastTextID)
SELECT 42752,0,0,'',42752 WHERE @lashtail_vision_old
UNION ALL
SELECT 50738,0,0,'',50738 WHERE @lashtail_vision_old;

INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, Comment)
SELECT 15,42752,0,0,9,0,26359,'Hu''rala: Mind Vision requires active See Raptor' WHERE @lashtail_vision_old
UNION ALL
SELECT 15,50738,0,0,9,0,26773,'Thaalia: Mind Vision requires active See Raptor' WHERE @lashtail_vision_old;

INSERT INTO spell_script_names (spell_id, ScriptName)
SELECT 79834,'spell_lashtail_vision_hatchling' WHERE @lashtail_vision_old;

INSERT INTO spell_target_position
    (id, target_map, target_position_x, target_position_y, target_position_z, target_orientation)
SELECT 79834,0,-12161.7,-1818.5,94.0228,2.99907 WHERE @lashtail_vision_old
UNION ALL
SELECT 79845,0,-12161.7,-1818.5,94.0228,2.99907 WHERE @lashtail_vision_old;

INSERT INTO creature_text
    (CreatureID, GroupID, ID, Text, Type, Language, Probability, Emote, Duration, Sound, BroadcastTextID, comment)
SELECT 42842,0,0,'',15,0,100,0,0,0,42745,'Mandokir welcomes the hatchling' WHERE @lashtail_vision_old
UNION ALL
SELECT 42842,1,0,'',15,0,100,0,0,0,42746,'Mandokir reaches the top of the ramp' WHERE @lashtail_vision_old
UNION ALL
SELECT 42842,2,0,'',15,0,100,0,0,0,42747,'Mandokir speaks about Ohgan' WHERE @lashtail_vision_old
UNION ALL
SELECT 42842,3,0,'',15,0,100,0,0,0,42748,'Mandokir reaches the training area' WHERE @lashtail_vision_old;

COMMIT;
