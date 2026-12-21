-- Let the actual Bladefist Bay receivers reopen the delivery for qualified arrivals.
-- The original quest still controls Victory, race, acceptance, and the unique starting item.
INSERT IGNORE INTO creature_queststarter (id, quest)
SELECT receiver.id, receiver.quest
FROM creature_questender receiver
JOIN creature spawn ON spawn.id = receiver.id AND spawn.map = 1 AND spawn.areaId = 374
JOIN quest_template_addon addon ON addon.ID = receiver.quest AND addon.PrevQuestID = 25265
WHERE receiver.quest = 25266
  AND ((receiver.id = 39609 AND spawn.guid = 79300) OR (receiver.id = 86884 AND spawn.guid = 350400));
