-- Keep both original banner templates, scene packages and escort paths.
UPDATE gameobject_template SET ScriptName='go_tanaan_assault_banner'
WHERE (entry=240006 AND type=22 AND Data0=179989 OR entry=241036 AND type=22 AND Data0=187381)
  AND ScriptName='';

UPDATE spell_scene SET ScriptName='scene_tanaan_assault_banner'
WHERE (MiscValue=1021 AND SceneScriptPackageID=1406 OR MiscValue=1022 AND SceneScriptPackageID=1405)
  AND ScriptName='';

-- The Alliance scout retires its own banner after its own quest.
UPDATE conditions
SET ConditionValue1=38445, Comment='The Assault Base - Naielle retires the banner after quest completion'
WHERE SourceTypeOrReferenceId=22 AND SourceGroup=9 AND SourceEntry=91929 AND SourceId=0
  AND ElseGroup=0 AND ConditionTypeOrReference=28 AND ConditionTarget=0 AND ConditionValue1=37935
  AND ConditionValue2=0 AND ConditionValue3=0 AND NegativeCondition=0;
