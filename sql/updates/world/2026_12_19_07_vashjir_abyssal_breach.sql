-- The original cavern returns follow Hallazeal and unlock their own Rift defense.
START TRANSACTION;

UPDATE quest_template_addon
SET PrevQuestID=CASE ID WHEN 26181 THEN 26143 WHEN 26182 THEN 26143 WHEN 26193 THEN 26181 WHEN 26194 THEN 26182 END
WHERE ID IN(26181,26182,26193,26194) AND PrevQuestID=0;

-- Restore the Legion objective text to match the existing 15-kill objectives.
UPDATE quest_template
SET LogDescription='Kill any 15 naga in the Abyssal Breach.',
    QuestDescription=CONCAT('The whispers of the elements are crowding my thoughts, $n...$b$bThe Throne of Tides is under siege!$b$b',
        'I cannot stand idly by while the naga threaten Neptulon''s realm. We must find a way to join forces with him.$b$b',
        CASE ID WHEN 26193 THEN 'Captain Taylor' ELSE 'Nazgrim' END,
        ' will escort me to the depths where I can commune directly with Neptulon.$b$b',
        'I must ask you to take a more violent path. Keep the enemy forces distracted until I arrive safely at entrance to the Throne of Tides.$b$b',
        'May the spirits see us through, $n.')
WHERE ID IN(26193,26194) AND LogDescription LIKE 'Speak to Erunak in %';

UPDATE quest_template
SET QuestCompletionLog='Speak with Legionnaire Nazgrim at the rim of the Abyssal Breach.'
WHERE ID=26194 AND QuestCompletionLog LIKE 'Speak with Legionnairre Nazgrim%';

-- Nazgrim's Abyssal Breach instance stays separate from the Shimmering Expanse.
-- The native faction is hostile to Alliance. This questgiver is on the shared ledge beside Taylor.
UPDATE creature_template
SET faction=1595, unit_flags=unit_flags|256, flags_extra=flags_extra|2
WHERE entry=44540 AND faction=29;

INSERT IGNORE INTO creature
    (guid,id,map,zoneId,areaId,spawnMask,phaseMask,position_x,position_y,position_z,orientation,spawntimesecs,curhealth)
VALUES (162825,44540,0,5145,5047,1,1,-5847.33,5405.84,-1221.27,5.68217,300,1);

DELETE FROM creature_questender WHERE id=44540 AND quest=25592;

-- TDB 735.00 Depthseeker combat. Existing native Warrior/Depthseeker credit stays intact.
UPDATE creature_template SET AIName='SmartAI' WHERE entry=42819 AND AIName='' AND ScriptName='';

INSERT IGNORE INTO smart_scripts
    (entryorguid,source_type,id,link,event_type,event_chance,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type,comment)
VALUES (42819,0,0,0,0,100,5000,6000,12000,14000,11,79086,2,'Azsh''ir Depthseeker - Chain Lightning');

COMMIT;
