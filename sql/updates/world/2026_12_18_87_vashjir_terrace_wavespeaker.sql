-- The original public cave actors retain their full quest and blade dialogue.
-- Their terrace counterparts have only the second-vision turn-in and its handoff.
INSERT IGNORE INTO `creature_template`
(`entry`,`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,`npcflag`,
 `speed_walk`,`speed_run`,`speed_fly`,`scale`,`baseattacktime`,`unit_class`,`unit_flags`,`unit_flags2`,`ScriptName`)
SELECT IF(`entry`=39881,920391,920392),`minlevel`,`maxlevel`,`HealthScalingExpansion`,`exp`,`faction`,2,
       `speed_walk`,`speed_run`,`speed_fly`,`scale`,`baseattacktime`,`unit_class`,`unit_flags`,`unit_flags2`,'npc_vashjir_terrace_wavespeaker'
FROM `creature_template` WHERE `entry` IN(39881,40919);

INSERT IGNORE INTO `creature_template_wdb`
(`Entry`,`Name1`,`Title`,`TypeFlags`,`TypeFlags2`,`Type`,`Family`,`Classification`,
 `Displayid1`,`Displayid2`,`Displayid3`,`Displayid4`,`HpMulti`,`PowerMulti`,`RequiredExpansion`,`VerifiedBuild`)
SELECT IF(`Entry`=39881,920391,920392),`Name1`,`Title`,`TypeFlags`,`TypeFlags2`,`Type`,`Family`,`Classification`,
       `Displayid1`,`Displayid2`,`Displayid3`,`Displayid4`,`HpMulti`,`PowerMulti`,`RequiredExpansion`,`VerifiedBuild`
FROM `creature_template_wdb` WHERE `Entry` IN(39881,40919);

INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES (920391,25755),(920392,25966);
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES (920391,25892),(920392,25967);

UPDATE `creature_template` SET `ScriptName`='npc_vashjir_terrace_handoff' WHERE `entry`=48901 AND `ScriptName`='';
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (79048,'spell_vashjir_terrace_handoff');
