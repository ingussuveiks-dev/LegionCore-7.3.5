-- Both versions of Disarming Sha'naar require eight crystals from distinct personal spawns.
UPDATE `gameobject_template` SET `questItem1`=128433
WHERE `entry`=243794 AND `type`=3 AND `Data0`=1691 AND `Data1`=243794
  AND `Data30`=61851 AND `questItem1`=0;
