-- Preserve the existing stone positions while restoring their actual Lightning and Primal templates.
UPDATE creature SET id=CASE guid
    WHEN 14578513 THEN 69770 WHEN 14578531 THEN 70196
    WHEN 14578537 THEN 70198 WHEN 14578538 THEN 70200 END
WHERE map=1064 AND ((id=70197 AND guid IN (14578513,14578531)) OR
    (id=70199 AND guid IN (14578537,14578538)));

-- This island already has the three Spirit Ritual Stones. Remove the nearby generic copies.
DELETE duplicate FROM creature AS duplicate
JOIN creature AS original ON original.map=1064 AND
    ((duplicate.guid=14578474 AND original.guid=218595 AND original.id=70203) OR
     (duplicate.guid=14578487 AND original.guid=217477 AND original.id=70201) OR
     (duplicate.guid=14578488 AND original.guid=217388 AND original.id=70204))
WHERE duplicate.map=1064 AND duplicate.id=70197;

-- The second Cera stone is present in the 5.4.8 world archive at Diremoor.
INSERT IGNORE INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation)
VALUES (567341,70614,1064,6507,6507,6891.37,6281.81,1.57469,5.47317);

UPDATE creature_template
SET ScriptName='npc_iot_ritual_stone', npcflag=npcflag|16777216, unit_flags=unit_flags|768
WHERE entry IN (69770,70196,70197,70198,70199,70200,70201,70203,70204,70614)
    AND AIName='' AND ScriptName IN ('','npc_iot_ritual_stone');

INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type,add_npc_flag)
VALUES (69770,138054,1,0,1),(70196,138054,1,0,1),(70197,138054,1,0,1),(70198,138054,1,0,1),
       (70199,138054,1,0,1),(70200,138054,1,0,1),(70201,138054,1,0,1),(70203,138054,1,0,1),
       (70204,138054,1,0,1),(70614,138054,1,0,1);

-- Native Perform Ritual targets nearby creature entries. The script keeps the actual clicked stone.
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,Comment)
VALUES (13,1,138054,0,31,0,3,70203,'Perform Ritual - Echo of Kros stone'),
       (13,1,138054,1,31,0,3,70201,'Perform Ritual - Warlord Teng stone'),
       (13,1,138054,2,31,0,3,70204,'Perform Ritual - Kordok stone'),
       (13,1,138054,3,31,0,3,69770,'Perform Ritual - Electromancer Jule stone'),
       (13,1,138054,4,31,0,3,70196,'Perform Ritual - Qinor stone'),
       (13,1,138054,5,31,0,3,70197,'Perform Ritual - Ancient Mogu Guardian stone'),
       (13,1,138054,6,31,0,3,70614,'Perform Ritual - Diremoor Cera stone'),
       (13,1,138054,7,31,0,3,70199,'Perform Ritual - Ihgaluk Cera stone'),
       (13,1,138054,8,31,0,3,70198,'Perform Ritual - Windweaver Akilamon stone'),
       (13,1,138054,9,31,0,3,70200,'Perform Ritual - Drakkari Colossus stone');

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (138054,'spell_isle_thunder_perform_ritual'),(139912,'spell_isle_thunder_weekly_tracking');

UPDATE quest_template_addon SET PrevQuestID=32707 WHERE ID=32708 AND PrevQuestID=0;
UPDATE quest_template SET Flags=Flags|32768 WHERE ID IN (32640,32641);
UPDATE quest_template_addon SET PrevQuestID=32708, SpecialFlags=SpecialFlags|1
WHERE ID IN (32640,32641) AND PrevQuestID IN (0,32708);
