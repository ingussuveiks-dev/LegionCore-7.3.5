-- Baine's Tauren handoff follows War Dance. Tal's quest option uses the 26972 Thunder Bluff to Orgrimmar spell.
UPDATE quest_template_addon SET PrevQuestID = 24540 WHERE ID = 26397 AND PrevQuestID = 0;
UPDATE quest_template SET RewardNextQuest = 26397 WHERE ID = 24540 AND RewardNextQuest = 0;

DELETE FROM gossip_menu_option WHERE MenuID = 4326 AND OptionID = 1;
INSERT INTO gossip_menu_option (MenuID, OptionID, OptionNpc, OptionText, OptionBroadcastTextID, VerifiedBuild)
VALUES (4326, 1, 0, 'Send me to Orgrimmar.', 42892, 26972);

DELETE FROM smart_scripts WHERE entryorguid = 2995 AND source_type = 0 AND id IN (3, 4);
INSERT INTO smart_scripts
    (entryorguid, source_type, id, link, event_type, event_chance, event_param1, event_param2,
     action_type, action_param1, action_param2, target_type, comment)
VALUES
    (2995, 0, 3, 4, 62, 100, 4326, 1, 11, 80231, 2, 7, 'Tal - Quest flight selection - Cast Thunder Bluff to Orgrimmar'),
    (2995, 0, 4, 0, 61, 100, 0, 0, 72, 0, 0, 7, 'Tal - Quest flight selection - Close gossip');

-- The mark may have already completed the quest when Tal is first approached.
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 15 AND SourceGroup = 4326 AND SourceEntry = 1;
DELETE FROM conditions WHERE SourceTypeOrReferenceId = 22 AND SourceGroup = 4 AND SourceEntry = 2995 AND SourceId = 0;
INSERT INTO conditions
    (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup, ConditionTypeOrReference,
     ConditionTarget, ConditionValue1, Comment)
VALUES
    (15, 4326, 1, 0, 0, 9, 0, 26397, 'Tal - Show quest flight while Walk With The Earth Mother is active'),
    (15, 4326, 1, 0, 1, 28, 0, 26397, 'Tal - Show quest flight while the mark is ready for turn-in'),
    (22, 4, 2995, 0, 0, 9, 0, 26397, 'Tal - Require an active quest for the flight action'),
    (22, 4, 2995, 0, 1, 28, 0, 26397, 'Tal - Allow the flight action before reward of the completed quest');
