-- The native 70504 display carries the two dagger visuals through SpellVisualKit 69403.
UPDATE `creature_template_wdb`
SET `Displayid1` = 70504, `Displayid2` = 0
WHERE `Entry` = 108325 AND `Displayid1` = 39409 AND `Displayid2` = 70504
  AND `Displayid3` = 0 AND `Displayid4` = 0;
