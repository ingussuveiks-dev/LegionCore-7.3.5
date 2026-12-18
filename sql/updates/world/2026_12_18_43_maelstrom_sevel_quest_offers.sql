-- These campaign quests all follow Call of the Earthen Ring (44544),
-- which makes Advisor Sevel visible. Keep his existing offers.
DELETE guardian_offer
FROM creature_queststarter AS guardian_offer
JOIN creature_queststarter AS sevel_offer ON sevel_offer.id = 96746 AND sevel_offer.quest = guardian_offer.quest
JOIN creature AS sevel ON sevel.guid = 339810 AND sevel.id = sevel_offer.id
    AND sevel.map = 1469 AND sevel.phaseId = '5352'
JOIN creature_template AS sevel_template ON sevel_template.entry = sevel.id AND (sevel_template.npcflag & 2) <> 0
WHERE guardian_offer.id = 400009
  AND guardian_offer.quest IN (41740, 41741, 41770, 41772, 41775, 42141, 42142, 42184,
      42188, 42200, 42208, 42977, 42986, 42988, 42996, 44465);
