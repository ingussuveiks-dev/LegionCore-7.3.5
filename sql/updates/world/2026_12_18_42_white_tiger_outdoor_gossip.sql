-- Xuen also starts and ends quests on the outdoor Kun-Lai map. His trial
-- speeches, gossip and flag changes belong to the scenario copy on map 1526.
INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 22, script.id + 1, script.entryorguid, script.source_type, 0,
    22, 1, 1526, 0, 0, 0, 0, '', 'Xuen - trial event requires the Temple of the White Tiger scenario map'
FROM smart_scripts AS script
WHERE script.entryorguid = 60968 AND script.source_type = 0 AND script.event_type <> 61
  AND NOT EXISTS (
      SELECT 1 FROM conditions AS existing
      WHERE existing.SourceTypeOrReferenceId = 22 AND existing.SourceGroup = script.id + 1
        AND existing.SourceEntry = script.entryorguid AND existing.SourceId = script.source_type
        AND existing.ElseGroup = 0 AND existing.ConditionTypeOrReference = 22
        AND existing.ConditionTarget = 1 AND existing.ConditionValue1 = 1526 AND existing.NegativeCondition = 0
  );

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3,
    NegativeCondition, ErrorTextId, ScriptName, Comment)
SELECT 15, gossip.MenuID, gossip.OptionID, 0, 0,
    22, 1, 1526, 0, 0, 0, 0, '', 'Xuen - trial gossip requires the Temple of the White Tiger scenario map'
FROM gossip_menu_option AS gossip
WHERE (gossip.MenuID, gossip.OptionID, gossip.OptionBroadcastTextID) IN ((19076, 0, 102395), (19100, 0, 102739))
  AND NOT EXISTS (
      SELECT 1 FROM conditions AS existing
      WHERE existing.SourceTypeOrReferenceId = 15 AND existing.SourceGroup = gossip.MenuID
        AND existing.SourceEntry = gossip.OptionID AND existing.SourceId = 0 AND existing.ElseGroup = 0
        AND existing.ConditionTypeOrReference = 22 AND existing.ConditionTarget = 1
        AND existing.ConditionValue1 = 1526 AND existing.NegativeCondition = 0
  );
