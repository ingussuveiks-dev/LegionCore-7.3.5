-- Restore the 7.3.5 final Spirit Wall models and Opening interaction.
-- The retired spell 127683 has no loaded 26972 definition. The scoped switch
-- handles credit after the real 3365 Opening cast has passed the native lock.
UPDATE gameobject_template
SET type=10, displayId=12443, castBarCaption='Deactivating', Data0=1691, Data1=30277, Data3=1000,
    Data6=0, Data13=1, Data14=33516, Data16=1, ScriptName='go_crumbling_hall_switch'
WHERE entry=214477 AND displayId IN (299,12443) AND ScriptName IN ('','go_crumbling_hall_switch');

UPDATE gameobject_template SET displayId=11003, Data2=3000, Data6=0, Data8=1, Data9=1
WHERE entry=214473 AND type=0 AND displayId IN (299,11003);

UPDATE gameobject_template SET ScriptName='go_crumbling_hall_artifact'
WHERE entry=214394 AND type=3 AND displayId=11533 AND Data0=1690 AND Data1=43146
    AND ScriptName IN ('','go_crumbling_hall_artifact');

-- Retain the lower left orb 97135 and the shared decorative pedestals.
-- The wall and relic at these coordinates are now published per quest owner.
UPDATE gameobject SET rotation0=0, rotation1=0, rotation2=0, rotation3=1
WHERE guid=97135 AND id=214477 AND map=870 AND areaId=6503 AND orientation=0;

DELETE FROM gameobject WHERE map=870 AND areaId=6503 AND
    ((guid=96747 AND id=214477) OR (guid=96746 AND id=214473) OR (guid=87283 AND id=214394));

UPDATE gameobject_loot_template SET Chance=100
WHERE Entry=43146 AND Item=87790 AND Reference=0 AND QuestRequired=1 AND MinCount=1 AND MaxCount=1;
