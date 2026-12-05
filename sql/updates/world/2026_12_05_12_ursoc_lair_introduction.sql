-- Play the existing Ursoc's Lair title scene during the incomplete Guardian quest.
UPDATE `spell_area`
SET `quest_end` = 0
WHERE `spell` = 200590 AND `area` = 7974 AND `quest_start` = 40647 AND `quest_start_status` = 8
    AND `quest_end` = 40647 AND `quest_end_status` = 66 AND `autocast` = 1;
