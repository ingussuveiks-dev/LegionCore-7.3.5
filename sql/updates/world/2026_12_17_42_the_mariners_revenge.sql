-- The dock offer follows Reeltime Strategy. Existing accepted voyages still use the same objectives.
UPDATE quest_template_addon SET PrevQuestID=31189 WHERE ID=31190 AND PrevQuestID=0;
UPDATE creature_template SET ScriptName='npc_mariners_revenge'
WHERE entry IN(63317,64350) AND AIName='' AND ScriptName IN('','npc_mariners_revenge');
UPDATE creature_template SET spell1=125243 WHERE entry=64235 AND VehicleId=2357 AND spell1=0;
INSERT IGNORE INTO creature_questender (id,quest) VALUES (64379,31190);

INSERT IGNORE INTO spell_script_names (spell_id,ScriptName)
VALUES (125243,'spell_mariner_launch_harpoon'),(125245,'spell_mariner_harpoon_impact'),
       (125776,'spell_mariner_wound_jiao'),(125777,'spell_mariner_wound_jiao'),
       (125778,'spell_mariner_wound_jiao'),(125779,'spell_mariner_wound_jiao');
INSERT IGNORE INTO conditions
    (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
     ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES (13,3,125245,0,0,31,0,3,64222,0,0,0,'','Harpoon targets the bow'),
       (13,3,125245,0,1,31,0,3,64228,0,0,0,'','Harpoon targets the port side'),
       (13,3,125245,0,2,31,0,3,64229,0,0,0,'','Harpoon targets the starboard side'),
       (13,3,125245,0,3,31,0,3,64230,0,0,0,'','Harpoon targets the stern'),
       (13,1,125776,0,0,31,0,3,63330,0,0,0,'','Jiao bow wound'),
       (13,1,125777,0,0,31,0,3,63330,0,0,0,'','Jiao port wound'),
       (13,1,125778,0,0,31,0,3,63330,0,0,0,'','Jiao starboard wound'),
       (13,1,125779,0,0,31,0,3,63330,0,0,0,'','Jiao stern wound');

INSERT IGNORE INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextID,comment)
VALUES (64378,0,0,'',12,0,100,64310,'Captain leads to the dock'),
       (64378,1,0,'',12,0,100,64311,'Captain calls the player to the cannon'),
       (64378,2,0,'',12,0,100,64312,'Captain names the four targets'),
       (64378,3,0,'',12,0,100,64313,'Captain clarifies the instructions'),
       (64378,4,0,'',12,0,100,64314,'Captain names the weak points'),
       (64378,5,0,'',12,0,100,64317,'Captain aims his harpoon'),
       (64378,6,0,'',12,0,100,64318,'Captain throws his harpoon'),
       (64378,7,0,'',12,0,100,64319,'Bow weak point defeated'),
       (64378,8,0,'',12,0,100,64321,'Port weak point defeated'),
       (64378,9,0,'',12,0,100,64322,'Starboard weak point defeated'),
       (64378,10,0,'',12,0,100,64315,'Stern weak point defeated'),
       (64378,11,0,'',12,0,100,64316,'Captain addresses the retreating Jiao'),
       (64378,12,0,'',12,0,100,64320,'Captain sends Jiao away'),
       (64378,13,0,'',12,0,100,68504,'Captain returns to shore');
