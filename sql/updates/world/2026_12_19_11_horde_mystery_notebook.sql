-- Restore the Frostwall introduction before Estelle's existing Numismatics offer.
SET @mystery_notebook_existing = (SELECT COUNT(*) FROM creature_queststarter WHERE quest=38306);

INSERT IGNORE INTO creature_queststarter (id, quest)
SELECT actor.entry, quest.ID
FROM creature_template AS actor
JOIN creature AS spawn ON spawn.id=actor.entry AND spawn.guid=261198 AND spawn.map=1153
JOIN creature_questender AS receiver ON receiver.id=6566 AND receiver.quest=38306
JOIN quest_template AS quest ON quest.ID=receiver.quest AND quest.MinLevel=100
  AND quest.Flags=262144 AND quest.AllowableRaces=234881970
JOIN quest_template_addon AS followup ON followup.ID=38346 AND followup.PrevQuestID=quest.ID
WHERE actor.entry=91072 AND (actor.npcflag & 2)<>0 AND spawn.spawnMask<>0
  AND @mystery_notebook_existing=0;
