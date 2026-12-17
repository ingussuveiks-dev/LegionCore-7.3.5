-- Restore the original 96591 follower at the verified Hardwrench Hideaway landing area.
-- Keep it during the delivery and its two Bwemba hand-ins, ending at the Bad Supplies reward.
INSERT IGNORE INTO spell_area
(spell,area,quest_start,quest_end,aura_spell,racemask,classmask,active_event,gender,autocast,quest_start_status,quest_end_status)
VALUES (96591,1739,29236,29238,0,234881970,0,0,2,1,74,11);

-- Keep the existing transport but only expose or invoke it on an active 29236 log entry.
INSERT IGNORE INTO conditions
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,
 ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment)
VALUES
 (15,6944,2,0,0,9,0,29236,0,0,0,0,'','Thysta: Hardwrench Hideaway travel quest in progress'),
 (15,6944,2,0,1,28,0,29236,0,0,0,0,'','Thysta: retry the flight with the objective complete'),
 (22,4,1387,0,0,9,0,29236,0,0,0,0,'','Thysta: original flight action requires the active quest'),
 (22,4,1387,0,1,28,0,29236,0,0,0,0,'','Thysta: allow return before the quest reward');
