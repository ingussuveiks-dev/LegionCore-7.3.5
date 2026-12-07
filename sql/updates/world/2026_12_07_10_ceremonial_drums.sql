-- Torv's Thunder Totem offer opens after the original Huln campaign finale.
UPDATE `quest_template_addon` SET `PrevQuestID`=39992
WHERE `ID`=42622 AND `PrevQuestID`=38909;

-- Native kill rewards now dispatch the original personal summon 214759 for
-- the eligible players of these Thunder Totem kills.
DELETE FROM `smart_scripts`
WHERE `entryorguid`=108145 AND `source_type`=0 AND `id`=0
  AND `event_type`=6 AND `action_type`=50 AND `action_param1`=250905;

-- The lower hall is reported as zone 7731. Its separately authored 6500
-- remains available alongside the phase used by the placed drums.
UPDATE `phase_definitions` SET `phaseId`='6500 5977'
WHERE `zoneId`=7731 AND `entry`=400 AND `phaseId`='6500';
