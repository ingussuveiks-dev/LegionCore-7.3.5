-- The 26972 client scene creates the jumping salmon along Path 16543 and reports each catch.
START TRANSACTION;

INSERT IGNORE INTO `world_quest_update`
    (`QuestID`,`Timer`,`VariableID`,`VariableID1`,`Value`,`Value1`,`AreaID`,`EventID`,`VerifiedBuild`)
VALUES (41253,43200,10918,0,1,0,'7732',0,0);

INSERT IGNORE INTO `spell_scene`
    (`SceneScriptPackageID`,`MiscValue`,`PlaybackFlags`,`CustomDuration`,`ScriptName`,`comment`)
VALUES (1576,1217,17,0,'scene_highmountain_spearfishing','Migrating Highmountain Salmon - native interactive scene');

INSERT IGNORE INTO `spell_area`
    (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`classmask`,`active_event`,`gender`,`autocast`,`quest_start_status`)
VALUES (205405,7732,41253,0,0,0,0,0,2,1,8);

COMMIT;
