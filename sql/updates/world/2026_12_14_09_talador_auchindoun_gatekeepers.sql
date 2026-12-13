-- Auchenai Precipice, WoD recorded placements for the two gatekeepers and both applicants.
INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,phaseMask,PhaseId,position_x,position_y,position_z,orientation,spawntimesecs) VALUES
(146980554,79970,1116,6662,7114,1,1,'',2332.34,2412.58,126.565,5.3104,120),
(146980555,79977,1116,6662,7114,1,1,'',2334.95,2414.6,126.566,5.29009,120),
(146980556,79978,1116,6662,7114,1,1,'',2319.82,2369.62,126.644,6.23258,120),
(146980557,79979,1116,6662,7114,1,1,'',2397.33,2409.49,126.644,4.36427,120);

UPDATE creature_template SET ScriptName='npc_talador_auchindoun_gatekeeper' WHERE entry IN(79970,79977) AND ScriptName='' AND AIName='';
UPDATE creature_template SET gossip_menu_id=16447 WHERE entry=79970 AND gossip_menu_id=0;
INSERT INTO gossip_menu_option (MenuID,OptionID,OptionNpc,OptionText,OptionBroadcastTextID,ActionMenuID,ActionPoiID,BoxCoded,BoxMoney,BoxText,BoxBroadcastTextID,VerifiedBuild) VALUES
(16447,0,0,'',81956,0,0,0,0,'',0,26972);
UPDATE quest_template_addon SET PrevQuestID=34776 WHERE ID=36518 AND PrevQuestID=0;
UPDATE quest_template_addon SET PrevQuestID=34777 WHERE ID=36519 AND PrevQuestID=0;
INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) VALUES
(15,16447,0,0,0,9,0,34776,0,0,0,0,'','Challenge Dalu with the Horde quest'),
(15,16447,0,0,1,9,0,34777,0,0,0,0,'','Challenge Dalu with the Alliance quest'),
(15,16448,0,0,0,9,0,34776,0,0,0,0,'','Challenge Halaari with the Horde quest'),
(15,16448,0,0,1,9,0,34777,0,0,0,0,'','Challenge Halaari with the Alliance quest'),
(19,0,36518,0,0,8,0,34776,0,0,0,0,'condition_talador_has_garrison','Recruit Aeda after the gatekeepers and after establishing a garrison'),
(19,0,36519,0,0,8,0,34777,0,0,0,0,'condition_talador_has_garrison','Recruit Illona after the gatekeepers and after establishing a garrison');

-- Keep the original localized speech and sounds from the matching broadcast records.
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,MinTimer,MaxTimer,SpellID,comment) VALUES
(79970,0,0,'',12,0,100,0,0,0,81958,0,0,0,'Dalu accepts the duel'),
(79970,1,0,'',14,0,100,0,0,0,81998,0,0,0,'Dalu defends the gateway'),
(79970,2,0,'',12,0,100,0,0,0,81963,0,0,0,'Dalu yields'),
(79977,0,0,'',12,0,100,0,0,0,81969,0,0,0,'Halaari accepts the duel'),
(79977,1,0,'',14,0,100,0,0,0,81996,0,0,0,'Halaari defies the challenger'),
(79977,2,0,'',12,0,100,0,0,0,81968,0,0,0,'Halaari yields');
