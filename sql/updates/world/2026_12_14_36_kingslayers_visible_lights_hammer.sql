-- Light's Hammer is the visible source of Revealing Light in the Keep approach.
-- The second display is the invisible trigger model, which is chosen at random.
UPDATE `creature_template_wdb`
SET `Displayid2` = 0
WHERE `Entry` = 108476 AND `Displayid1` = 41039 AND `Displayid2` = 11686
  AND `Displayid3` = 0 AND `Displayid4` = 0;
