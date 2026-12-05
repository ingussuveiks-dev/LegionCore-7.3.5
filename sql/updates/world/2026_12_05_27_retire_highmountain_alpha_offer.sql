-- A Timely Opportunity was replaced in released Legion by An Ancient Secret (39577).
-- Mayla retains the live route and all existing turn-in relations.
DELETE FROM `creature_queststarter` WHERE `id`=99153 AND `quest`=40312;

-- Remove the alpha offer's synthetic completion, leaving unrelated or shared scripts intact.
DELETE s FROM `quest_start_scripts` s
JOIN `quest_template` q ON q.`ID`=40312 AND q.`StartScript`=s.`id`
LEFT JOIN `quest_template` other ON other.`StartScript`=s.`id` AND other.`ID`<>q.`ID`
WHERE s.`id`=40312 AND other.`ID` IS NULL AND s.`delay`=0 AND s.`command`=7
  AND s.`datalong`=40312 AND s.`datalong2`=0 AND s.`dataint`=0
  AND s.`x`=0 AND s.`y`=0 AND s.`z`=0 AND s.`o`=0;

UPDATE `quest_template` q LEFT JOIN `quest_start_scripts` s ON s.`id`=q.`StartScript`
SET q.`StartScript`=0 WHERE q.`ID`=40312 AND q.`StartScript`=40312 AND s.`id` IS NULL;
