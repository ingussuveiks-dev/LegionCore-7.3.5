-- The original shared letter and journal let every eligible player read their own quest objective.
UPDATE `gameobject_template`
SET `ScriptName`='go_tanaan_obstacle_document'
WHERE `entry` IN (240888,240889) AND `type`=10 AND `ScriptName`='';
