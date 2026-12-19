-- The original casting option opens Khadgar's first scrying scene for the accepted quest.
UPDATE `spell_scene` SET `ScriptName`='scene_talador_khadgar_task'
WHERE `SceneScriptPackageID`=997 AND `MiscValue`=840
  AND `PlaybackFlags`=16 AND `CustomDuration`=0 AND COALESCE(`ScriptName`,'')='';

INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 169319,'spell_talador_khadgar_task_credit' WHERE NOT EXISTS (
    SELECT 1 FROM `spell_script_names` WHERE `spell_id`=169319 AND `ScriptName`='spell_talador_khadgar_task_credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=16796 AND `SourceEntry`=1
  AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=9 AND `ConditionTarget`=0
  AND `ConditionValue1`=35994 AND `ConditionValue2`=0 AND `ConditionValue3`=0 AND `NegativeCondition`=0;
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,
 `ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,16796,1,0,0,9,0,35994,0,0,0,0,'','Eyes of the Archmage: start scrying while the quest is incomplete');
