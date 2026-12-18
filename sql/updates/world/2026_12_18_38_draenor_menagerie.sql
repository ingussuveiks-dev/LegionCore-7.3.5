UPDATE creature_template
SET ScriptName = 'npc_PetBattleTrainer'
WHERE entry IN (79751, 85419, 85420, 85463, 85517, 85622, 85627, 85652, 85659, 85685, 89129, 89130, 89131);

DELETE FROM conditions
WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0
  AND SourceEntry IN (36423, 36469, 36483, 36662, 37644, 37645)
  AND ScriptName = 'condition_draenor_menagerie_quest';

INSERT INTO conditions (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, ElseGroup,
    ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition,
    ErrorTextId, ScriptName, Comment)
VALUES
    (19,0,36423,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Alliance Pets Versus Pests in own level three garrison'),
    (19,0,36469,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Horde Pets Versus Pests in own level three garrison'),
    (19,0,36483,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Alliance daily with active level one or two menagerie'),
    (19,0,36662,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Horde daily with active level one or two menagerie'),
    (19,0,37644,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Alliance daily with active level three menagerie'),
    (19,0,37645,0,0,27,0,98,3,0,0,0,'condition_draenor_menagerie_quest','Horde daily with active level three menagerie');

DELETE FROM creature_questender
WHERE (id = 79858 AND quest IN (36483, 37644)) OR (id = 85418 AND quest IN (36662, 37645));
