-- Gloom'rel already opens the shared Chalice only for players with Mining 230.
-- The quest itself needs the same native admission gate while the object is open.
UPDATE `quest_template_addon` SET `RequiredSkillID`=186,`RequiredSkillPoints`=230
WHERE `ID`=4083 AND `RequiredSkillID`=0 AND `RequiredSkillPoints`=0;
