-- Restore the private Krolmir ride and the original Thunderfall actors.
START TRANSACTION;
UPDATE creature_template SET ScriptName='npc_krolmir_jokkum' WHERE entry=30331 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_krolmir_thorim' WHERE entry=30390 AND AIName='' AND ScriptName='';
UPDATE creature_template SET ScriptName='npc_krolmir_veranus' WHERE entry=30393 AND AIName='' AND ScriptName='';

-- Keep the conversation and the native selection cast. Completion follows the meeting.
UPDATE smart_scripts SET link=0
WHERE entryorguid=30105 AND source_type=0 AND id=1 AND link=2 AND event_type=61 AND action_type=11 AND action_param1=61319;
DELETE FROM smart_scripts
WHERE entryorguid=30105 AND source_type=0 AND id=2 AND event_type=61 AND action_type=85 AND action_param1=56545;

INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,
    ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(15,9900,0,0,0,9,0,13010,0,0,0,0,'','Krolmir: active incomplete quest'),
(15,9900,0,0,0,5,0,1119,240,0,0,0,'','Krolmir: Friendly or higher with the Sons of Hodir'),
(15,9899,0,0,0,9,0,13010,0,0,0,0,'','Krolmir: active incomplete quest'),
(15,9899,0,0,0,5,0,1119,240,0,0,0,'','Krolmir: Friendly or higher with the Sons of Hodir');

INSERT INTO spell_script_names (spell_id,ScriptName) VALUES
(61319,'spell_krolmir_start'),
(56650,'spell_krolmir_arrival');

INSERT INTO spell_target_position (id,target_map,target_position_x,target_position_y,target_position_z,target_orientation) VALUES
(56649,571,7989.938,-3195.042,922.6224,3.572167);

INSERT INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES
(30393,46598,1,0);
INSERT INTO vehicle_template_accessory (EntryOrAura,accessory_entry,seat_id,minion,description,summontype,summontimer) VALUES
(30393,30390,0,0,'Veranus - Thorim at Thunderfall',8,0);

INSERT INTO waypoint_data (id,point,position_x,position_y,position_z) VALUES
(3033101,1,7837.09,-3235.54,853.878),
(3033101,2,7828.62,-3230.38,855.915),
(3033101,3,7793.78,-3219.74,861.146),
(3033101,4,7765.22,-3225.37,864.083),
(3033101,5,7736.73,-3226.5,861.458),
(3033100,1,7357.09,-2865.4,803.501),
(3033100,2,7355.18,-2904.32,821.008),
(3033100,3,7355.47,-2946.65,833.092),
(3033100,4,7358.79,-2974.21,845.018),
(3033100,5,7360.87,-2994.78,845.989),
(3033100,6,7378.76,-3035.89,840.6),
(3033100,7,7411.66,-3072.21,837.577),
(3033100,8,7454,-3088.7,837.577),
(3033100,9,7496.08,-3113.92,837.583),
(3033100,10,7536.84,-3136.49,837.581),
(3033100,11,7564.74,-3145.14,844.831),
(3033100,12,7604.36,-3171.26,850.887),
(3033100,13,7635.47,-3207.21,857.19),
(3033100,14,7657.86,-3219.26,863.19),
(3033100,15,7685.42,-3218.98,867.141),
(3033100,16,7706.54,-3219.74,864.333),
(3033100,17,7747.33,-3226.99,862.458),
(3033100,18,7796.66,-3221.78,860.646),
(3033100,19,7827.6,-3229.27,856.415),
(3033100,20,7846.17,-3253.24,852.128),
(3033100,21,7849.41,-3270.86,854.538),
(3033100,22,7853.12,-3268.03,853.50),
(3039300,1,7915.017578,-3202.903076,899.580872),
(3039300,2,7889.363770,-3236.394043,899.580872),
(3039300,3,7865.838867,-3266.453369,899.580872),
(3039300,4,7929.517578,-3369.971191,899.580872)
;

INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,comment) VALUES
(30331,0,0, 'Hold on, little $r.',12,0,100,0,0,0, 'King Jokkum - Mount up'),
(30331,1,0, 'Thorim! Come, show yourself!',14,0,100,0,0,0, 'King Jokkum - Conversation start'),
(30331,2,0, 'The deeds of your $r servant defy $g his:her; stature, Stormlord. $g His:Her; efforts have succeeded in softening the hearts of my people.',12,0,100,396,0,0, 'King Jokkum - Conversation 20 sec in'),
(30331,3,0, 'Never have such humble words come from mighty Thorim. I shall deliver your words to Dun Niffelem.',12,0,100,396,0,0, 'King Jokkum - Conversation 40 sec in'),
(30331,4,0, 'The events of that dark day are hereby forgiven by my people.  They shall never again be spoken of.',12,0,100,396,0,0, 'King Jokkum - Conversation 48 sec in'),
(30331,5,0, 'To signify our reforged friendship, I have something which belongs to you...',12,0,100,0,0,0, 'King Jokkum - Conversation 57 sec in'),
(30331,6,0, 'As the great explosion filled the region, my father cast a rune at the great hammer that it might not be had by our enemies. It was his final act...',12,0,100,396,0,0, 'King Jokkum - Conversation 63 sec in'),
(30331,7,0, 'We welcome the opportunity to fight by your side, mighty Thorim.',12,0,100,0,0,0, 'King Jokkum - Conversation 75 sec in'),
(30331,8,0, 'I must return to Dun Niffilem. We shall speak again soon, Stormlord.',12,0,100,396,0,0, 'King Jokkum - Conversation 80 sec in'),
(30390,0,0, 'King Jokkum, you have summoned me?',12,0,100,0,0,0, 'Thorim  - Conversation 18 sec in'),
(30390,1,0, 'Jokkum, son of Arngrim, I have always regretted my actions here. In my grief, I brought great harm to those closest to me.',12,0,100,0,0,0, 'Thorim  - Conversation 26 sec in'),
(30390,2,0, 'I would ask your forgiveness for the suffering I have caused you and your people.',12,0,100,0,0,0, 'Thorim - Conversation 32 sec in'),
(30390,3,0, 'Krolmir... I thank you Jokkum. I hadn''t dared hope it still existed. It shall soon see glorious battle once again!',12,0,100,396,0,0, 'Thorim - Conversation 68 sec in')
;

COMMIT;
