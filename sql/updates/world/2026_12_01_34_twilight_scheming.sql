-- The original Twilight Scheming and its introductions are class quests for Priests.
UPDATE `quest_template_addon`
SET `AllowableClasses` = 16
WHERE `ID` IN (28308, 28309, 28323, 28476, 28478) AND `AllowableClasses` = 0;
