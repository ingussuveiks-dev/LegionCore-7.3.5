-- Cove Skrog and Hatecoil Slavemaster are separate objectives in Plunder the Cove.
-- Both TDB reference templates have no KillCredit1 alias for Cove Skrog.
UPDATE `creature_template_wdb`
SET `KillCredit1` = 0
WHERE `entry` = 89097 AND `KillCredit1` = 90109;
