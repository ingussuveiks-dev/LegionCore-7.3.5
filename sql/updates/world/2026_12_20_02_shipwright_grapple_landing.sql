-- Bind the original Iron Docks grapple to its quest-scoped launch while preserving the original lock and spell.
UPDATE `gameobject_template`
SET `ScriptName`='go_iron_docks_blackrock_grapple'
WHERE `entry`=241130 AND `type`=10 AND `Data0`=1852 AND `Data10`=182725 AND `ScriptName`='';
