UPDATE creature_template SET ScriptName='npc_bind_the_glamour_chief'
WHERE entry=62771 AND AIName='' AND ScriptName IN ('','npc_bind_the_glamour_chief');

INSERT IGNORE INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,BroadcastTextID,comment)
VALUES (63118,0,0,'',12,0,100,62590,'Rikkitun begins the ritual walk'),
       (63118,1,0,'',12,0,100,62594,'Rikkitun finishes the ritual');

-- 26972 SceneScriptPackage 219 contains Bind The Glamour, linked from native 130243 effect 197 / misc 80.
INSERT IGNORE INTO spell_scene (SceneScriptPackageID,MiscValue,PlaybackFlags,CustomDuration,ScriptName,comment)
VALUES (219,80,1,0,'','Bind the Glamour');
